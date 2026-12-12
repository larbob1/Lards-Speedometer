"""Browser integration using Qt widget signals; test-only WASM, never deployed."""
from pathlib import Path
from tempfile import TemporaryDirectory
import traceback
from playwright.sync_api import sync_playwright

URL = "http://127.0.0.1:8766/Lards-Speedometer/"


def exercise(page):
    page.goto(URL, wait_until="domcontentloaded", timeout=60000)
    page.wait_for_function("window.__speedoTestSnapshot && document.documentElement.dataset.speedoReady === 'true'", timeout=120000)
    def cmd(action, value=0):
        before = page.evaluate("window.__speedoTestAck")
        if action in (0, 1):
            target = "#speedo-test-import" if action == 0 else "#speedo-test-export"
            page.locator(target).click()
        else:
            page.evaluate("([a, v]) => window.__speedoTestInvoke(a, v)", [action, value])
        page.wait_for_function("n => window.__speedoTestAck === n", arg=before + 1, timeout=15000)

    def wait(expression, arg=None):
        page.wait_for_function(expression, arg=arg, timeout=15000)

    def snapshot():
        return page.evaluate("window.__speedoTestSnapshot")

    initial = snapshot()["theme"]
    cmd(2, 3)
    wait("window.__speedoTestSnapshot.layers === 3")
    edited = snapshot()["theme"]
    assert edited != initial
    cmd(5)
    wait("s => window.__speedoTestSnapshot.theme !== s", edited)
    reordered = snapshot()["theme"]
    cmd(3)
    wait("s => window.__speedoTestSnapshot.theme === s", edited)
    cmd(4)
    wait("s => window.__speedoTestSnapshot.theme === s", reordered)
    cmd(8, 123)
    cmd(9, 1)
    wait("window.__speedoTestSnapshot.mph === 123 && window.__speedoTestSnapshot.unit === 1")
    # No browser download should be requested for a rejected filename.
    # Check the synchronous outcome of the actual export method.
    cmd(14)
    assert "1-64" in snapshot()["status"], snapshot()
    cmd(12, 0)
    with page.expect_download(timeout=15000) as download:
        cmd(1)
    file = download.value
    assert file.suggested_filename == "My-Speedometer.speedo", file.suggested_filename
    data = Path(file.path()).read_bytes()
    assert data.decode() == snapshot()["theme"]
    assert len(data) <= 8192

    def import_data(payload, filename, expected_result):
        before = page.evaluate('window.__speedoTestImport.sequence')
        # Use an actual filesystem file in both engines rather than a
        # synthetic in-memory FileList. Keep it alive until completion.
        with TemporaryDirectory() as temp:
            path = Path(temp) / filename
            path.write_bytes(payload)
            with page.expect_file_chooser(timeout=15000) as chooser:
                cmd(0)
            picker = page.locator("#speedo-import-picker")
            picker.wait_for(state="attached", timeout=15000)
            chooser.value.set_files(str(path))
            wait("n => window.__speedoTestImport.sequence === n", before + 1)
            completion = page.evaluate("window.__speedoTestImport")
            assert completion["result"] == expected_result, (filename, completion, snapshot())
            assert completion["size"] == (len(payload) if expected_result == 1 else 0), completion
            picker.wait_for(state="detached", timeout=15000)
            print(f"Import completed: {filename}, {completion}", flush=True)

    import_data(b"x" * 8193, "Oversized.speedo", -1)
    wait("window.__speedoTestSnapshot.status.includes('8 KiB')")
    print("Oversized import rejected without replacing editor state", flush=True)
    assert snapshot()["theme"] == reordered
    import_data(b"version 2\n", "Malformed.speedo", 1)
    wait("window.__speedoTestSnapshot.status.includes('Invalid theme')")
    print("Invalid theme rejected without replacing editor state", flush=True)
    assert snapshot()["theme"] == reordered
    cmd(13)
    cmd(10, 0)
    wait("s => window.__speedoTestSnapshot.theme === s", reordered)
    cmd(13)
    cmd(10, 1)
    wait("s => window.__speedoTestSnapshot.theme === s", initial)
    import_data(data, "RoundTrip.speedo", 1)
    wait("s => window.__speedoTestSnapshot.theme === s", reordered)
    wait("window.__speedoTestSnapshot.dirty === 0")
    for index, count in enumerate((4, 15, 2, 5)):
        cmd(7, index)
        if index:
            cmd(10, 1)
        wait("n => window.__speedoTestSnapshot.layers === n", count)
    print("Editor signals, history, templates, units, filename rejection, real browser download, round trip and invalid imports verified")


failures = []
with sync_playwright() as pw:
    for kind in (pw.chromium, pw.firefox):
        try:
            with kind.launch(headless=True) as browser:
                page = browser.new_page(viewport={"width": 1440, "height": 900}, accept_downloads=True)
                errors = []
                page.on("pageerror", lambda error: errors.append(str(error)))
                try:
                    exercise(page)
                    assert not errors, errors
                except Exception:
                    try:
                        print(f"{kind.name}: last editor state:", page.evaluate("window.__speedoTestSnapshot"))
                    except Exception:
                        pass
                    try:
                        print(f"{kind.name}: last import completion:", page.evaluate("window.__speedoTestImport"))
                    except Exception:
                        pass
                    print(f"{kind.name}: browser errors:", errors)
                    raise
                print(f"{kind.name}: interaction checks passed")
        except Exception:
            failures.append(kind.name)
            traceback.print_exc()
if failures:
    raise SystemExit("Interaction failures: " + ", ".join(failures))
