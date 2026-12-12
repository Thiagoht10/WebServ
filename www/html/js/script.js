"use strict";

const byId = (id) => document.getElementById(id);
const serverOrigin = /^https?:$/.test(location.protocol) ? location.origin : "";
const timeoutMs = 8000;
const bodyLimit = 1024 * 1024;
const parallelRequests = 50;
const contentPreviewLimit = 16384;
const decoder = new TextDecoder();
const logConsole = byId("test-logs");
const initialLogs = logConsole.textContent;
const logHeading = initialLogs.split("\n")[0];
const serverStatus = byId("server-status");
const serverStatusText = document.createTextNode("Not tested");
serverStatus.lastChild.replaceWith(serverStatusText);
const dot = serverStatus.querySelector(".dot");

const uploadHeaders = {"Content-Type": "application/octet-stream"};
const testFileName = "/uploads/webserv-lab-<id>.txt";
const sampleFile = new TextEncoder().encode("Webserv Lab\n");
const fallback404 = "<!DOCTYPE html><html><head><title>404</title></head><body><h1>404</h1></body></html>";
const otherPort = location.port === "8081" ? "8080" : "8081";

const testPaths = {
    get: "/index.html",
    post: testFileName,
    delete: testFileName,
    static: "/css/style.css",
    upload: testFileName,
    cgi: "/cgi-bin/hello.py",
    autoindex: "/uploads/",
    redirect: "/antigo",
    "not-found": "/not-found.html",
    method: "/index.html",
    "body-limit": testFileName,
    concurrency: `${parallelRequests} parallel GET /index.html`,
    ports: `:${otherPort}/index.html`,
    index: "/",
    forbidden: "/cgi-bin/",
    "error-page": "/missing.html"
};

const tests = Array.from(document.querySelectorAll(".test-card"), (card) => {
    const name = card.dataset.test;
    const path = testPaths[name];
    card.querySelector(".request-path").textContent = path;
    return {card, name, path, state: "pending", expected: Number(card.dataset.expected)};
});

const testControls = document.querySelectorAll(
    '[data-action="run-test"], #run-all-tests, #reset-tests'
);

function setServerStatus(label, color) {
    serverStatusText.textContent = label;
    dot.style.backgroundColor = `var(--${color})`;
}

function log(message) {
    if (logConsole.textContent === initialLogs) {
        logConsole.textContent = logHeading;
    }
    const timestamp = new Date().toLocaleTimeString();
    logConsole.append(`\n[${timestamp}] ${message}`);
}

async function request(path, options = {}) {
    if (!serverOrigin) {
        throw new Error("Open this page over HTTP on the Webserv origin.");
    }
    const url = new URL(path, serverOrigin);
    const sameOrigin = url.origin === serverOrigin;
    const controller = new AbortController();
    const timeout = setTimeout(() => controller.abort(), timeoutMs);
    const start = performance.now();

    try {
        const response = await fetch(url, {
            cache: "no-store",
            redirect: "manual",
            ...options,
            signal: controller.signal
        });
        if (sameOrigin) {
            setServerStatus("Responding", "green");
        }
        const bytes = new Uint8Array(await response.arrayBuffer());
        return {response, bytes, elapsed: performance.now() - start};
    } catch (error) {
        if (sameOrigin) {
            setServerStatus("No response", "red");
        }
        if (controller.signal.aborted) {
            throw new Error(`Request timed out after ${timeoutMs / 1000}s (${url.pathname}).`);
        }
        throw error;
    } finally {
        clearTimeout(timeout);
    }
}

function check(test, {response, elapsed}, problem = "") {
    const received = response.status || (response.type === "opaqueredirect" ? "3xx" : "—");
    return {received, elapsed, passed: received === test.expected && !problem, note: problem};
}

function temporaryPath() {
    const id = Array.from(crypto.getRandomValues(new Uint32Array(2)), (value) => value.toString(16).padStart(8, "0"));
    return testFileName.replace("<id>", id.join(""));
}

async function testUpload(test) {
    const path = temporaryPath();
    const body = test.name === "body-limit" ? new Uint8Array(bodyLimit + 1) : sampleFile;
    log(`POST ${path} (${body.byteLength} bytes)`);
    const uploaded = await request(path, {method: "POST", headers: uploadHeaders, body});
    if (uploaded.response.status !== 201) {
        if (test.name === "delete") {
            return {...check(test, uploaded), passed: false, note: "Could not create the file for DELETE. Received code is from POST."};
        }
        return check(test, uploaded);
    }

    let deleted = false;
    try {
        if (test.name === "upload") {
            const downloaded = await request(path);
            const matches = downloaded.response.status === 200 && downloaded.bytes.length === body.length
                && downloaded.bytes.every((byte, index) => byte === body[index]);
            const note = matches ? "" : `Upload returned 201, but readback HTTP ${downloaded.response.status} did not return the original file.`;
            return check(test, uploaded, note);
        }
        if (test.name === "delete") {
            const removal = await request(path, {method: "DELETE"});
            deleted = removal.response.status === 204;
            if (!deleted) {
                return check(test, removal);
            }
            const readback = await request(path);
            const note = readback.response.status === 404 ? "" : `GET after DELETE returned ${readback.response.status}; expected 404.`;
            return check(test, removal, note);
        }
        return check(test, uploaded);
    } finally {
        if (!deleted) {
            try {
                const {response} = await request(path, {method: "DELETE"});
                if (response.status !== 204 && response.status !== 404) {
                    log(`Cleanup of ${path} returned HTTP ${response.status}.`);
                }
            } catch (error) {
                log(`Cleanup of ${path} failed. ${error.message}`);
            }
        }
    }
}

async function testConcurrentRequests(test) {
    const start = performance.now();
    const requests = Array.from({length: parallelRequests}, (_, index) =>
        request(`/index.html?webserv-lab=${index}`));
    const results = await Promise.allSettled(requests);
    const passed = results.filter(({status, value}) =>
        status === "fulfilled" && value.response.status === test.expected).length;
    const firstFailure = results.find(({status, value}) =>
        status === "rejected" || value.response.status !== test.expected);
    const failure = firstFailure?.reason?.message ?? firstFailure?.value?.response.status;
    const note = `${passed}/${parallelRequests} requests returned HTTP ${test.expected}.`
        + (firstFailure ? ` First failure: ${failure}.` : "");
    return {received: `${passed}/${parallelRequests}`, elapsed: performance.now() - start,
        passed: passed === parallelRequests, note};
}

async function executeTest(test) {
    switch (test.name) {
        case "post":
        case "delete":
        case "upload":
        case "body-limit":
            return testUpload(test);
        case "concurrency":
            return testConcurrentRequests(test);
        case "ports": {
            const secondary = new URL("/index.html", serverOrigin || location.href);
            secondary.port = otherPort;
            try {
                return check(test, await request(secondary));
            } catch (error) {
                if (serverOrigin && error instanceof TypeError) {
                    return {received: "—", unverified: true,
                        note: `Cannot read ${secondary.origin}. The port may be unreachable or the response blocked by CORS.`};
                }
                throw error;
            }
        }
    }

    const result = await request(test.path, {method: test.card.dataset.method});
    if (test.name === "redirect" && result.response.type === "opaqueredirect") {
        const final = await request(test.path, {redirect: "follow"});
        const root = new URL("/", serverOrigin).href;
        if (final.response.redirected && final.response.url === root && final.response.status === 200) {
            return {received: "3xx", elapsed: result.elapsed + final.elapsed, unverified: true,
                note: "The redirect reached / with HTTP 200. The browser hides the original 3xx code, so HTTP 301 was not verified."};
        }
        return check(test, result, `Expected a redirect to /. Received HTTP ${final.response.status} at ${final.response.url}.`);
    }

    if (result.response.status !== test.expected) {
        return check(test, result);
    }

    const body = decoder.decode(result.bytes);
    let problem = "";
    switch (test.name) {
        case "static":
            if (!body.trim() || !/^text\/css\b/i.test(result.response.headers.get("Content-Type") ?? "")) {
                problem = "Expected a non-empty stylesheet served as text/css.";
            }
            break;
        case "cgi":
            if (!body.trim() || /^application\/octet-stream\b/i.test(result.response.headers.get("Content-Type") ?? "")) {
                problem = "Expected CGI output from hello.py.";
            }
            break;
        case "autoindex":
            if (!/<ul\b[^>]*>[\s\S]*<\/ul>/i.test(body)) {
                problem = "Expected an HTML directory listing.";
            }
            break;
        case "index": {
            const index = await request("/index.html");
            if (!body.trim() || index.response.status !== 200 || body !== decoder.decode(index.bytes)) {
                problem = "Expected / to serve the same document as /index.html.";
            }
            break;
        }
        case "error-page":
            if (!body.trim() || body.trim() === fallback404) {
                problem = "Expected a non-empty custom 404 page. Check the configured error_page file.";
            }
            break;
    }
    return check(test, result, problem);
}

function setTestState(test, state, received = "—", elapsed) {
    test.state = state;
    const card = test.card;
    card.dataset.status = state === "unverified" || state === "running" ? "pending" : state;
    card.querySelector(".status-label").textContent = state.toUpperCase();
    card.querySelector(".received-code").textContent = received;
    card.querySelector(".response-time").textContent = elapsed === undefined ? "—" : `${Math.round(elapsed)} ms`;
    const icon = {passed: "check", failed: "x"}[state] ?? "clock";
    card.querySelector(".state-icon use").setAttribute("href", `#icon-${icon}`);
    card.querySelector("button span").textContent = state === "running" ? "Running…" : "Run Test";
}

function updateSummary() {
    const total = tests.length;
    const passed = tests.filter(({state}) => state === "passed").length;
    const failed = tests.filter(({state}) => state === "failed").length;
    const unverified = tests.filter(({state}) => state === "unverified").length;
    const verified = passed + failed;
    const count = (value) => String(value).padStart(2, "0");
    byId("stat-total").textContent = total;
    byId("stat-passed").textContent = count(passed);
    byId("stat-failed").textContent = count(failed);
    byId("stat-pending").textContent = count(total - verified);
    byId("test-progress").setAttribute("aria-valuemax", total);
    byId("test-progress").setAttribute("aria-valuenow", verified);
    byId("progress-percent").textContent = `${Math.round(verified / total * 100)}%`;
    byId("progress-passed").style.width = `${passed / total * 100}%`;
    byId("progress-failed").style.width = `${failed / total * 100}%`;
    byId("progress-count").textContent = `${verified} of ${total} tests verified`
        + (unverified ? ` · ${unverified} unverified` : "");
    byId("success-rate").textContent = `Success rate: ${verified ? `${Math.round(passed / verified * 100)}%` : "—"}`;
}

async function runTests(selection) {
    testControls.forEach((button) => { button.disabled = true; });
    try {
        for (const test of selection) {
            const name = test.card.querySelector("h3").textContent;
            const start = performance.now();
            setTestState(test, "running");
            updateSummary();
            try {
                const result = await executeTest(test);
                const state = result.unverified ? "unverified" : result.passed ? "passed" : "failed";
                setTestState(test, state, result.received, result.elapsed ?? performance.now() - start);
                const details = result.note ? ` ${result.note}` : "";
                log(`${state.toUpperCase()} ${name} (${test.path}). Expected ${test.expected}, received ${result.received}.${details}`);
            } catch (error) {
                setTestState(test, "failed", "—", performance.now() - start);
                log(`FAILED ${name} (${test.path}). ${error.message}`);
            }
            updateSummary();
        }
    } finally {
        testControls.forEach((button) => { button.disabled = false; });
    }
}

function resetTests() {
    for (const test of tests) {
        setTestState(test, "pending");
    }
    byId("filter-all").checked = true;
    setServerStatus("Not tested", "yellow");
    logConsole.textContent = initialLogs;
    updateSummary();
}

function parseHeaders(text) {
    const headers = new Headers();
    for (const line of text.split(/\r?\n/)) {
        if (!line.trim()) {
            continue;
        }
        const separator = line.indexOf(":");
        if (separator <= 0) {
            throw new Error(`Invalid header line: ${line}`);
        }
        headers.append(line.slice(0, separator).trim(), line.slice(separator + 1).trim());
    }
    return headers;
}

const requestForm = byId("request-form");
const requestMethod = byId("request-method");
const requestBody = byId("request-body");
const sendButton = byId("send-request");
const copyLabel = byId("copy-logs").lastChild;
let copyLabelTimeout;

function updateRequestMethod() {
    requestBody.disabled = requestMethod.value === "GET";
}

async function sendRequest() {
    if (sendButton.disabled) {
        return;
    }
    const method = requestMethod.value;
    const path = byId("request-path").value.trim();
    const status = byId("response-status");
    const time = byId("response-time");
    const size = byId("response-size");
    const headersOutput = byId("response-headers");
    const bodyOutput = byId("response-body");
    sendButton.disabled = true;
    status.textContent = "Sending…";
    time.textContent = "Time: —";
    size.textContent = "Size: —";
    headersOutput.textContent = "—";
    bodyOutput.textContent = "—";

    try {
        if (!serverOrigin) {
            throw new Error("Open this page over HTTP on the Webserv origin.");
        }
        if (!path.startsWith("/") || new URL(path, serverOrigin).origin !== serverOrigin) {
            throw new Error("Enter a path on this server, starting with /.");
        }
        const headers = parseHeaders(byId("request-headers").value);
        const body = requestBody.disabled ? undefined : requestBody.value || undefined;
        const {response, bytes, elapsed} = await request(path, {method, headers, body});
        const redirect = response.type === "opaqueredirect";
        const code = redirect ? "3xx (exact status unavailable)" : `${response.status} ${response.statusText}`.trim();
        status.textContent = `Status: ${code}`;
        time.textContent = `Time: ${Math.round(elapsed)} ms`;
        size.textContent = redirect ? "Size: —" : `Size: ${bytes.length} B`;
        headersOutput.textContent = Array.from(response.headers, ([name, value]) => `${name}: ${value}`).join("\n")
            || (redirect ? "Redirect headers are hidden by the browser." : "No headers.");
        bodyOutput.textContent = decoder.decode(bytes.subarray(0, contentPreviewLimit)) || "No response body.";
        if (bytes.length > contentPreviewLimit) {
            bodyOutput.append("\n… Response preview truncated.");
        }
        log(`${method} ${path} → ${code} (${Math.round(elapsed)} ms)`);
    } catch (error) {
        status.textContent = "Request error";
        bodyOutput.textContent = error.message;
        log(`Request error (${method} ${path}). ${error.message}`);
    } finally {
        sendButton.disabled = false;
    }
}

async function copyLogs() {
    let label = " Copied";
    try {
        await navigator.clipboard.writeText(logConsole.textContent);
    } catch {
        const range = document.createRange();
        range.selectNodeContents(logConsole);
        const selection = window.getSelection();
        selection.removeAllRanges();
        selection.addRange(range);
        label = " Press Ctrl+C or ⌘C";
    }
    clearTimeout(copyLabelTimeout);
    copyLabel.textContent = label;
    copyLabelTimeout = setTimeout(() => { copyLabel.textContent = " Copy"; }, 2500);
}

for (const test of tests) {
    test.card.querySelector("button").addEventListener("click", () => runTests([test]));
}
byId("run-all-tests").addEventListener("click", () => {
    tests.forEach((test) => setTestState(test, "pending"));
    runTests(tests);
});
byId("reset-tests").addEventListener("click", resetTests);
byId("clear-logs").addEventListener("click", () => { logConsole.textContent = logHeading; });
byId("copy-logs").addEventListener("click", copyLogs);
requestMethod.addEventListener("change", updateRequestMethod);
sendButton.addEventListener("click", sendRequest);
requestForm.addEventListener("submit", (event) => {
    event.preventDefault();
    sendRequest();
});

byId("server-address").textContent = serverOrigin || "Open over HTTP";
if (!serverOrigin) {
    setServerStatus("Open over HTTP", "yellow");
}
updateRequestMethod();
updateSummary();
