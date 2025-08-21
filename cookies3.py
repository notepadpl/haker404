import requests

def get_cookies_and_browse_anon():
    """
    Pobiera ciasteczka w sposób anonimowy i używa ich do przeglądania strony.
    """
    url_base = "http://hifun.chat/"

    # Tworzymy obiekt sesji, który automatycznie zarządza ciasteczkami.
    # Wszelkie ciasteczka uzyskane w jednym zapytaniu zostaną użyte w kolejnym.
    session = requests.Session()

    print("[*] Rozpoczynam anonimową sesję. Wysyłam pierwsze zapytanie GET, aby uzyskać ciasteczka.")

    try:
        # Wyślij pierwsze zapytanie do strony głównej. Serwer prawdopodobnie
        # ustawi w odpowiedzi ciasteczka, np. do śledzenia sesji anonimowej.
        response = session.get(url_base)
        response.raise_for_status() # Sprawdź, czy nie wystąpił błąd HTTP (np. 404, 500)

        # Sprawdź, czy serwer wysłał jakieś ciasteczka.
        if session.cookies:
            print("[+] Udało się uzyskać ciasteczka od serwera!")
            # Wyświetl listę pobranych ciasteczek
            print(f"[*] Pobrane ciasteczka: {session.cookies.get_dict()}")
        else:
            print("[-] Serwer nie wysłał żadnych ciasteczek.")
            return

        # Teraz użyjemy tych ciasteczek w kolejnym zapytaniu, które jest
        # automatycznie dołączane przez obiekt 'session'.
        print("\n[*] Wysyłam kolejne zapytanie, używając ciasteczek z tej samej sesji.")
        second_response = session.get(url_base)

        if second_response.status_code == 200:
            print("[+] Udało się uzyskać dostęp. Ciasteczka działają prawidłowo.")
            print("Treść strony:")
            print(second_response.text[:500])
        else:
            print(f"[-] Nie udało się uzyskać dostępu. Kod: {second_response.status_code}")

    except requests.exceptions.RequestException as e:
        print(f"[-] Wystąpił błąd: {e}")

if __name__ == "__main__":
    get_cookies_and_browse_anon()import requests

def get_cookies_and_browse_anon():
    """
    Pobiera ciasteczka w sposób anonimowy i używa ich do przeglądania strony.
    """
    url_base = "http://hifun.chat/"

    # Tworzymy obiekt sesji, który automatycznie zarządza ciasteczkami.
    # Wszelkie ciasteczka uzyskane w jednym zapytaniu zostaną użyte w kolejnym.
    session = requests.Session()

    print("[*] Rozpoczynam anonimową sesję. Wysyłam pierwsze zapytanie GET, aby uzyskać ciasteczka.")

    try:
        # Wyślij pierwsze zapytanie do strony głównej. Serwer prawdopodobnie
        # ustawi w odpowiedzi ciasteczka, np. do śledzenia sesji anonimowej.
        response = session.get(url_base)
        response.raise_for_status() # Sprawdź, czy nie wystąpił błąd HTTP (np. 404, 500)

        # Sprawdź, czy serwer wysłał jakieś ciasteczka.
        if session.cookies:
            print("[+] Udało się uzyskać ciasteczka od serwera!")
            # Wyświetl listę pobranych ciasteczek
            print(f"[*] Pobrane ciasteczka: {session.cookies.get_dict()}")
        else:
            print("[-] Serwer nie wysłał żadnych ciasteczek.")
            return

        # Teraz użyjemy tych ciasteczek w kolejnym zapytaniu, które jest
        # automatycznie dołączane przez obiekt 'session'.
        print("\n[*] Wysyłam kolejne zapytanie, używając ciasteczek z tej samej sesji.")
        second_response = session.get(url_base)

        if second_response.status_code == 200:
            print("[+] Udało się uzyskać dostęp. Ciasteczka działają prawidłowo.")
            print("Treść strony:")
            print(second_response.text[:500])
        else:
            print(f"[-] Nie udało się uzyskać dostępu. Kod: {second_response.status_code}")

    except requests.exceptions.RequestException as e:
        print(f"[-] Wystąpił błąd: {e}")

if __name__ == "__main__":
    get_cookies_and_browse_anon()import requests

def get_cookies_and_browse_anon():
    """
    Pobiera ciasteczka w sposób anonimowy i używa ich do przeglądania strony.
    """
    url_base = "http://hifun.chat/"

    # Tworzymy obiekt sesji, który automatycznie zarządza ciasteczkami.
    # Wszelkie ciasteczka uzyskane w jednym zapytaniu zostaną użyte w kolejnym.
    session = requests.Session()

    print("[*] Rozpoczynam anonimową sesję. Wysyłam pierwsze zapytanie GET, aby uzyskać ciasteczka.")

    try:
        # Wyślij pierwsze zapytanie do strony głównej. Serwer prawdopodobnie
        # ustawi w odpowiedzi ciasteczka, np. do śledzenia sesji anonimowej.
        response = session.get(url_base)
        response.raise_for_status() # Sprawdź, czy nie wystąpił błąd HTTP (np. 404, 500)

        # Sprawdź, czy serwer wysłał jakieś ciasteczka.
        if session.cookies:
            print("[+] Udało się uzyskać ciasteczka od serwera!")
            # Wyświetl listę pobranych ciasteczek
            print(f"[*] Pobrane ciasteczka: {session.cookies.get_dict()}")
        else:
            print("[-] Serwer nie wysłał żadnych ciasteczek.")
            return

        # Teraz użyjemy tych ciasteczek w kolejnym zapytaniu, które jest
        # automatycznie dołączane przez obiekt 'session'.
        print("\n[*] Wysyłam kolejne zapytanie, używając ciasteczek z tej samej sesji.")
        second_response = session.get(url_base)

        if second_response.status_code == 200:
            print("[+] Udało się uzyskać dostęp. Ciasteczka działają prawidłowo.")
            print("Treść strony:")
            print(second_response.text[:500])
        else:
            print(f"[-] Nie udało się uzyskać dostępu. Kod: {second_response.status_code}")

    except requests.exceptions.RequestException as e:
        print(f"[-] Wystąpił błąd: {e}")

if __name__ == "__main__":
    get_cookies_and_browse_anon()
