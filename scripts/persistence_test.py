"""Verify balance persistence and transfer validation with a temporary data file."""

import socket
import subprocess
import tempfile
import time
from contextlib import contextmanager
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


@contextmanager
def running_bank(directory):
    with subprocess.Popen([ROOT / "server"], cwd=directory, stdout=subprocess.DEVNULL) as server:
        try:
            for _ in range(100):
                try:
                    sock = socket.create_connection(("127.0.0.1", 8080), timeout=2)
                    break
                except ConnectionRefusedError:
                    if server.poll() is not None:
                        raise RuntimeError("bank server exited during startup") from None
                    time.sleep(0.05)
            else:
                raise RuntimeError("bank server did not start")
            with sock, sock.makefile("rwb") as stream:
                assert stream.readline().startswith(b"OK ")

                def command(line):
                    stream.write((line + "\n").encode())
                    stream.flush()
                    return stream.readline().decode().strip()

                yield command
        finally:
            server.terminate()
            server.wait(timeout=5)


with tempfile.TemporaryDirectory() as directory:
    with running_bank(directory) as command:
        assert command("OPEN Ada Lovelace 12345.67") == "OK 1000"
        assert command("OPEN Grace Hopper 1.5e308") == "OK 1001"
        assert command("OPEN Alan Turing 1.5e308") == "OK 1002"
        source = command("BALANCE 1001")
        destination = command("BALANCE 1002")
        assert command("TRANSFER 1001 1002 1e308").startswith("ERR ")
        assert command("BALANCE 1001") == source
        assert command("BALANCE 1002") == destination
        assert command("DEPOSIT 1000 0.01") == "OK balance=12345.68"

    with running_bank(directory) as command:
        assert command("BALANCE 1000") == "OK Ada Lovelace balance=12345.68"
        assert command("BALANCE 1001") == source
        assert command("BALANCE 1002") == destination

print("ok: balances survive restart and an invalid transfer changes neither account")
