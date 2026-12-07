"""One storybook `mcp` server process over stdio, as mcp_stdio_test.py drives it."""

import json
import os
import queue
import subprocess
import tempfile
import threading

LEGACY_VERSION = "2025-06-18"
# Longer than any request takes, far shorter than the test's timeout in CTest: a server that
# stops answering fails the request it left unanswered, not the whole run.
REPLY_TIMEOUT = 30
EXIT_TIMEOUT = 60


class Session:
    """One server process; every reply line is parsed and kept, so stray output fails."""

    def __init__(self, storybook, *args, config=None):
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
            [storybook, "mcp", *args],
            stdin=subprocess.PIPE,
            stdout=subprocess.PIPE,
            stderr=self.stderr,
            cwd=self.workdir.name,
        )
        # Read on a thread, so that a reply can be waited for with a deadline (select() takes
        # no pipes on Windows); None marks the end of stdout.
        self.lines = queue.Queue()
        self.reader = threading.Thread(target=self._read, daemon=True)
        self.reader.start()
        self.next_id = 1

    def _read(self):
        for line in self.process.stdout:
            self.lines.put(line)
        self.lines.put(None)

    def send(self, message):
        self.process.stdin.write((json.dumps(message) + "\n").encode())
        self.process.stdin.flush()

    def reply(self, awaited="a reply"):
        try:
            line = self.lines.get(timeout=REPLY_TIMEOUT)
        except queue.Empty:
            raise AssertionError(f"no reply to {awaited} within {REPLY_TIMEOUT} s") from None
        if line is None:
            raise AssertionError(f"the server closed stdout before it answered {awaited}")
        return json.loads(line)

    def request(self, method, params=None):
        request_id = self.next_id
        self.next_id += 1
        message = {"jsonrpc": "2.0", "id": request_id, "method": method}
        if params is not None:
            message["params"] = params
        self.send(message)
        reply = self.reply(f"{method} (id {request_id})")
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
        self.process.stdin.close()
        try:
            self.process.wait(timeout=EXIT_TIMEOUT)
        except subprocess.TimeoutExpired:
            self.abandon()
            raise AssertionError(
                f"the server did not exit within {EXIT_TIMEOUT} s of its input's end") from None
        self.reader.join()
        out = b"".join(line for line in self._taken_all() if line is not None)
        self.stderr.seek(0)
        err = self.stderr.read().decode()
        self._clean_up()
        return self.process.returncode, out.decode(), err

    def abandon(self):
        """Kills the server if it still runs, as a test that ended early leaves it."""
        if self.process.poll() is None:
            self.process.kill()
            self.process.wait()
        self.reader.join()  # stdout ends with the process: closing it under the reader would fail
        self._clean_up()

    def _taken_all(self):
        """What the reader put in the queue and no reply took, once it has finished."""
        lines = []
        while not self.lines.empty():
            lines.append(self.lines.get_nowait())
        return lines

    def _clean_up(self):
        for stream in (self.process.stdin, self.process.stdout, self.stderr):
            stream.close()
        self.workdir.cleanup()
