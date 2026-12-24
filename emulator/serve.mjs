import http from "node:http";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { EMULATOR_CONFIG } from "./config/emulator_config.js";

const ROOT = path.dirname(fileURLToPath(import.meta.url));
const MIME = Object.freeze({
    ".html": "text/html; charset=utf-8",
    ".js": "text/javascript; charset=utf-8",
    ".mjs": "text/javascript; charset=utf-8",
    ".css": "text/css; charset=utf-8",
    ".wasm": "application/wasm",
    ".json": "application/json; charset=utf-8",
    ".svg": "image/svg+xml"
});

const server = http.createServer((req, res) => {
    const reqUrl = (req.url || "/").split("?")[0];
    const relPath = reqUrl === "/" ? "index.html" : reqUrl.replace(/^\/+/, "");
    const safePath = path.normalize(path.join(ROOT, relPath));

    if (!safePath.startsWith(ROOT)) {
        res.writeHead(403);
        res.end("Forbidden");
        return;
    }

    fs.readFile(safePath, (err, data) => {
        if (err) {
            res.writeHead(err.code === "ENOENT" ? 404 : 500);
            res.end(err.code === "ENOENT" ? "Not found" : "Server error");
            return;
        }
        const ext = path.extname(safePath).toLowerCase();
        res.writeHead(200, { "Content-Type": MIME[ext] || "application/octet-stream" });
        res.end(data);
    });
});

const host = EMULATOR_CONFIG.serverHost;
const port = Number(process.env.PORT) || EMULATOR_CONFIG.serverPort;
server.listen(port, host, () => {
    console.log(`PaperCode Emulator v${EMULATOR_CONFIG.version}: http://${host}:${port}`);
});
