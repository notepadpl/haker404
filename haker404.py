#pip install requests beautifulsoup4


import requests
from bs4 import BeautifulSoup
import csv
import time

BASE_URL = "http://go.hifun.chat"  # 🔧 <- Zmień na swoją domenę

# Najczęściej wrażliwe/ukryte pliki i katalogi
SENSITIVE_PATHS = [
    "/", "/admin/", "/login/", "/logout/", "/api/", "/api/user/",
    "/config", "/settings", "/dashboard", "/register", "/signup", "/panel",
    "/lina", "/debug/", "/robots.txt", "/sitemap.xml",
    "/.env", "/.git/", "/.gitignore", "/.htaccess", "/.DS_Store",
    "/config.js", "/backup.zip", "/db.sqlite3", "/database.sql",
    "/composer.json", "/env.bak", "/core/config/"
]

OUTPUT_CSV = "deep_django_scan_results.csv"

def is_debug_mode(text):
    return "Using the URLconf" in text and "Request Method:" in text

def try_parse_endpoints_from_debug(text):
    """Zwraca listę endpointów z Django debug output."""
    endpoints = []
    for line in text.splitlines():
        line = line.strip()
        if line.startswith("/") or "api/" in line:
            if line.endswith("/") and len(line) < 100:
                endpoints.append(line)
    return endpoints

def parse_sitemap(xml_content):
    """Zwraca listę URL-i z sitemap.xml"""
    urls = []
    soup = BeautifulSoup(xml_content, "xml")
    for loc in soup.find_all("loc"):
        urls.append(loc.text.strip())
    return urls

def scan():
    results = []
    print(f"\n🚀 Skanowanie: {BASE_URL}\n")

    for path in SENSITIVE_PATHS:
        url = BASE_URL + path
        try:
            r = requests.get(url, timeout=5)
            status = r.status_code
            content = r.text
            is_debug = is_debug_mode(content)
            found_endpoints = try_parse_endpoints_from_debug(content) if is_debug else []

            print(f"[{status}] {url}", end="")
            if is_debug:
                print("  ⚠️ DEBUG=True wykryto!")
            else:
                print()

            # Jeśli to sitemap.xml, to analizuj go
            sitemap_links = []
            if path == "/sitemap.xml" and status == 200:
                sitemap_links = parse_sitemap(content)
                print(f"   → Znaleziono {len(sitemap_links)} linków w sitemap.xml")

            results.append({
                "URL": url,
                "Status": status,
                "DEBUG_DETECTED": is_debug,
                "Found_Endpoints": "; ".join(found_endpoints),
                "Sitemap_URLs": "; ".join(sitemap_links)
            })

            time.sleep(0.3)

        except Exception as e:
            print(f"[ERROR] {url} => {e}")

    return results

def save_csv(results):
    with open(OUTPUT_CSV, "w", newline="", encoding="utf-8") as f:
        writer = csv.DictWriter(f, fieldnames=[
            "URL", "Status", "DEBUG_DETECTED", "Found_Endpoints", "Sitemap_URLs"
        ])
        writer.writeheader()
        for row in results:
            writer.writerow(row)

    print(f"\n✅ Wyniki zapisane w: {OUTPUT_CSV}")

if __name__ == "__main__":
    data = scan()
    save_csv(data)
