"""Launch smoke only: does not certify editor interaction or distribution."""
from playwright.sync_api import sync_playwright

URL = "http://127.0.0.1:8765/Lards-Speedometer/"
with sync_playwright() as pw:
    for kind in (pw.chromium, pw.firefox):
        with kind.launch(headless=True) as browser:
            page = browser.new_page(viewport={"width": 1440, "height": 900})
            errors = []
            page.on("pageerror", lambda error: errors.append(str(error)))
            page.goto(URL, wait_until="domcontentloaded", timeout=60000)
            page.wait_for_function("document.documentElement.dataset.speedoReady === 'true'", timeout=120000)
            page.locator("canvas").first.wait_for(state="visible", timeout=30000)
            assert not errors, errors
            print(f"{kind.name}: Qt designer event loop and visible canvas verified")
