#!/usr/bin/env python3
"""Drives a storybook's `mcp` command over stdio, the way an MCP client does.

    mcp_stdio_test.py <storybook executable>

It checks what the in-process tests cannot: the real binary, its real stdin and stdout, and
that stdout carries protocol lines only. Standard library only, so it runs wherever CTest does.
"""

import base64
import hashlib
import json
import os
import struct
import subprocess
import sys
import tempfile
import unittest

STORYBOOK = ""
LEGACY_VERSION = "2025-06-18"
STATELESS_VERSION = "2026-07-28"
PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
SKILLS_EXTENSION = "io.modelcontextprotocol/skills"


class Session:
    """One server process; every reply line is parsed and kept, so stray output fails."""

    def __init__(self, *args, config=None):
        self.workdir = tempfile.TemporaryDirectory()
        if config is not None:
            # Named explicitly: the demo's baked-in config would win over a search.
            path = os.path.join(self.workdir.name, "dearstorybook.json")
            with open(path, "w") as file:
                json.dump(config, file)
            args = ("--config", path, *args)
        # A file, not a pipe: nothing reads stderr before close(), and a server whose logs
        # filled a pipe would stop on the next line, with the test waiting for its reply.
        self.stderr = tempfile.TemporaryFile()
        self.process = subprocess.Popen(
            [STORYBOOK, "mcp", *args],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=self.stderr,
            cwd=self.workdir.name,
        )
        self.next_id = 1

    def send(self, message):
        self.process.stdin.write((json.dumps(message) + "\n").encode())
        self.process.stdin.flush()

    def reply(self):
        line = self.process.stdout.readline()
        if not line:
            raise AssertionError("the server closed stdout")
        return json.loads(line)

    def request(self, method, params=None):
        request_id = self.next_id
        self.next_id += 1
        message = {"jsonrpc": "2.0", "id": request_id, "method": method}
        if params is not None:
            message["params"] = params
        self.send(message)
        reply = self.reply()
        assert reply["jsonrpc"] == "2.0", reply
        assert reply["id"] == request_id, reply
        return reply

    def result(self, method, params=None):
        reply = self.request(method, params)
        assert "result" in reply, reply
        return reply["result"]

    def call_tool(self, name, arguments=None):
        return self.result("tools/call", {"name": name, "arguments": arguments or {}})

    def initialize(self):
        result = self.result(
            "initialize",
            {
                "protocolVersion": LEGACY_VERSION,
                "capabilities": {},
                "clientInfo": {"name": "mcp_stdio_test", "version": "1"},
            },
        )
        self.send({"jsonrpc": "2.0", "method": "notifications/initialized"})
        return result

    def close(self):
        """Ends the input; returns the exit code, any further stdout and stderr."""
        out, _ = self.process.communicate(timeout=60)
        self.workdir.cleanup()
        self.stderr.seek(0)
        err = self.stderr.read().decode()
        self.stderr.close()
        return self.process.returncode, out.decode(), err


def python_build(code):
    """A project whose build runs `code` in this Python: no compiler needed."""
    return {"build": {"command": [sys.executable, "-c", code]}}


def png_size(data):
    assert data[:8] == PNG_SIGNATURE, "not a PNG"
    assert data[12:16] == b"IHDR", "the PNG does not start with IHDR"
    return struct.unpack(">II", data[16:24])


class McpStdioTest(unittest.TestCase):
    def assertClosedCleanly(self, session):
        code, out, err = session.close()
        self.assertEqual(code, 0, err)
        self.assertEqual(out, "", "stdout carried more than replies")
        self.assertIn("is serving MCP", err)

    def test_legacy_session(self):
        session = Session()
        hello = session.initialize()
        self.assertEqual(hello["protocolVersion"], LEGACY_VERSION)
        self.assertEqual(hello["serverInfo"]["name"], "dearstorybook")
        self.assertEqual(set(hello["capabilities"]), {"tools", "resources", "prompts", "extensions"})
        self.assertEqual(hello["capabilities"]["extensions"], {SKILLS_EXTENSION: {}})
        self.assertIn("dsb://conventions", hello["instructions"])
        tools = [tool["name"] for tool in session.result("tools/list")["tools"]]
        self.assertIn("render", tools)
        self.assertNotIn("accept_baseline", tools)
        self.assertClosedCleanly(session)

    def test_render_returns_a_png_of_the_reported_size(self):
        session = Session()
        session.initialize()
        result = session.call_tool("render", {"story": "actions-button--default"})
        self.assertFalse(result.get("isError", False), result)
        images = [block for block in result["content"] if block["type"] == "image"]
        self.assertEqual(len(images), 1)
        self.assertEqual(images[0]["mimeType"], "image/png")
        width, height = png_size(base64.b64decode(images[0]["data"]))
        image = result["structuredContent"]["image"]
        self.assertEqual((width, height), (image["width"], image["height"]))
        self.assertClosedCleanly(session)

    def test_resources_and_prompts(self):
        session = Session()
        session.initialize()
        conventions = session.result("resources/read", {"uri": "dsb://conventions"})
        text = conventions["contents"][0]["text"]
        self.assertTrue(text.startswith("# Component conventions"), text[:80])
        self.assertIn("Project conventions", text)
        prompts = [prompt["name"] for prompt in session.result("prompts/list")["prompts"]]
        self.assertEqual(prompts, ["new_component", "review_component", "describe_visual_change"])
        self.assertClosedCleanly(session)

    def test_story_images_are_listed_and_read_as_pngs(self):
        session = Session()
        session.initialize()
        uri = "dsb://stories/actions-button--default/image.png"
        listed = [resource["uri"] for resource in session.result("resources/list")["resources"]]
        self.assertIn(uri, listed)
        contents = session.result("resources/read", {"uri": uri})["contents"]
        self.assertEqual(contents[0]["mimeType"], "image/png")
        width, height = png_size(base64.b64decode(contents[0]["blob"]))
        self.assertGreater(width * height, 0)
        self.assertClosedCleanly(session)

    def test_skills_as_a_filesystem_client_reads_them(self):
        # As mcpfs does: list from a null cursor, then read every manifest entry and check it
        # against the size and digest the manifest promised.
        session = Session()
        session.initialize()
        skills = session.result("skills/list", {"cursor": None})["skills"]
        self.assertEqual([skill["name"] for skill in skills], ["demo-storybook"])
        skill = skills[0]
        self.assertEqual(skill["uri"], "skill://demo-storybook/SKILL.md")
        self.assertEqual(skill["frontmatter"]["name"], "demo-storybook")
        uris = [entry["uri"] for entry in skill["resources"]]
        self.assertIn(skill["uri"], uris)
        for entry in skill["resources"]:
            contents = session.result("resources/read", {"uri": entry["uri"]})["contents"]
            self.assertEqual(len(contents), 1, entry["uri"])
            data = contents[0]["text"].encode()
            self.assertEqual(len(data), entry["size"], entry["uri"])
            self.assertEqual("sha256:" + hashlib.sha256(data).hexdigest(), entry["digest"],
                             entry["uri"])
        self.assertClosedCleanly(session)

    def test_stateless_requests_need_no_handshake(self):
        session = Session()
        discovered = session.result("server/discover", {
            "_meta": {"io.modelcontextprotocol/protocolVersion": STATELESS_VERSION}})
        self.assertIn(STATELESS_VERSION, discovered["supportedVersions"])
        listed = session.result("tools/call", {
            "name": "list_components",
            "arguments": {},
            "_meta": {"io.modelcontextprotocol/protocolVersion": STATELESS_VERSION},
        })
        self.assertEqual(listed["resultType"], "complete")
        ids = [c["id"] for c in listed["structuredContent"]["components"]]
        self.assertIn("actions-button", ids)
        self.assertClosedCleanly(session)

    def test_errors_keep_the_session_alive(self):
        session = Session()
        session.send({"jsonrpc": "2.0", "id": 1})  # no method
        self.assertEqual(session.reply()["error"]["code"], -32600)
        session.process.stdin.write(b"{not json\n")
        session.process.stdin.flush()
        self.assertEqual(session.reply()["error"]["code"], -32700)
        session.next_id = 2
        failed = session.call_tool("render", {"story": "actions-buton--default"})
        self.assertTrue(failed["isError"])
        self.assertIn("actions-button--default", failed["content"][0]["text"])
        self.assertClosedCleanly(session)

    def test_allow_write_offers_the_write_tools(self):
        session = Session("--allow-write")
        tools = [tool["name"] for tool in session.result("tools/list")["tools"]]
        self.assertEqual(tools[-2:], ["accept_baseline", "save_story"])
        self.assertClosedCleanly(session)

    def test_without_the_supervisor_reload_is_not_offered(self):
        session = Session("--no-supervisor")
        tools = [tool["name"] for tool in session.result("tools/list")["tools"]]
        self.assertIn("render", tools)
        self.assertNotIn("reload", tools)
        self.assertClosedCleanly(session)

    def test_reload_rebuilds_and_restarts_the_worker(self):
        session = Session(config=python_build("print('[1/1] Linking demo')"))
        session.initialize()
        tools = [tool["name"] for tool in session.result("tools/list")["tools"]]
        self.assertIn("reload", tools)
        reloaded = session.call_tool("reload")
        self.assertFalse(reloaded.get("isError", False), reloaded)
        self.assertEqual(reloaded["structuredContent"]["built"], True)
        self.assertEqual(reloaded["structuredContent"]["restarted"], True)
        # The new worker serves on, and the log kept what the old one said.
        listed = session.call_tool("list_stories", {"filter": "actions-*"})
        self.assertFalse(listed.get("isError", False), listed)
        logs = session.call_tool("get_logs", {"minLevel": "info"})["structuredContent"]
        messages = [entry["message"] for entry in logs["entries"]]
        self.assertTrue(any(m.startswith("Started worker 1 ") for m in messages), messages)
        self.assertTrue(any(m.startswith("Started worker 2 ") for m in messages), messages)
        self.assertClosedCleanly(session)

    def test_reload_reports_compiler_diagnostics_and_keeps_the_worker(self):
        failing = "import sys; print('src/ui/Badge.cpp:3:5: error: boom'); sys.exit(1)"
        session = Session(config=python_build(failing))
        session.initialize()
        reloaded = session.call_tool("reload")
        self.assertTrue(reloaded["isError"], reloaded)
        report = json.loads(reloaded["content"][0]["text"])
        self.assertEqual(report["built"], False)
        self.assertEqual(report["diagnostics"], [{"file": "src/ui/Badge.cpp", "line": 3,
                                                  "column": 5, "severity": "error",
                                                  "message": "boom"}])
        logs = session.call_tool("get_logs", {"minLevel": "info"})["structuredContent"]
        messages = [entry["message"] for entry in logs["entries"]]
        self.assertFalse(any(m.startswith("Started worker 2 ") for m in messages), messages)
        self.assertClosedCleanly(session)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    STORYBOOK = os.path.abspath(sys.argv.pop(1))  # the server runs in a temporary directory
    unittest.main(verbosity=2)
