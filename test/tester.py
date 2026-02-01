import requests
import json
import sys

# --- CONFIGURATION ---
BASE_URL = "http://127.0.0.1:3001"

# --- COLORS ---
GREEN = "\033[92m"
RED = "\033[91m"
RESET = "\033[0m"
BOLD = "\033[1m"

def log_pass(name, detail=""):
    print(f"[{GREEN}PASS{RESET}] {BOLD}{name}{RESET} {detail}")

def log_fail(name, expected, got):
    print(f"[{RED}FAIL{RESET}] {BOLD}{name}{RESET}")
    print(f"       Expected: {expected}")
    print(f"       Got:      {got}")

def run_tests():
    print(f"--- C-REST Framework Functional Tests Starting ({BASE_URL}) ---\n")
    
    total_tests = 0
    passed_tests = 0

    # ==========================================
    # TEST 1: Basic Ping (GET /ping)
    # ==========================================
    total_tests += 1
    try:
        r = requests.get(f"{BASE_URL}/ping", timeout=2)
        if r.status_code == 200 and r.text == "pong":
            log_pass("Health Check", "-> pong received")
            passed_tests += 1
        else:
            log_fail("Health Check", "Status 200 & Body 'pong'", f"Status {r.status_code} & Body '{r.text}'")
    except Exception as e:
        log_fail("Health Check", "Connection Successful", str(e))

    # ==========================================
    # TEST 2: Path Parameters (GET /users/:id)
    # ==========================================
    total_tests += 1
    user_id = "99"
    try:
        r = requests.get(f"{BASE_URL}/users/{user_id}", timeout=2)
        if r.status_code == 200:
            data = r.json()
            if data.get("id") == user_id and data.get("name") == "Demo User":
                log_pass("Path Parameters", f"-> User ID {user_id} correctly parsed")
                passed_tests += 1
            else:
                log_fail("Path Parameters", f"JSON id='{user_id}'", f"JSON {data}")
        else:
            log_fail("Path Parameters", "Status 200", f"Status {r.status_code}")
    except Exception as e:
        log_fail("Path Parameters", "Valid JSON response", str(e))

    # ==========================================
    # TEST 3: Query Parameters (GET /search?q=...)
    # ==========================================
    total_tests += 1
    query_val = "iphone"
    try:
        r = requests.get(f"{BASE_URL}/search", params={"q": query_val}, timeout=2)
        if r.status_code == 200:
            data = r.json()
            if data.get("query") == query_val:
                log_pass("Query Parameters", f"-> Search term '{query_val}' correctly parsed")
                passed_tests += 1
            else:
                log_fail("Query Parameters", f"query='{query_val}'", f"JSON {data}")
        else:
            log_fail("Query Parameters", "Status 200", f"Status {r.status_code}")
    except Exception as e:
        log_fail("Query Parameters", "Valid JSON response", str(e))

    # ==========================================
    # TEST 4: JSON Body & Logic (POST /calc/add)
    # ==========================================
    total_tests += 1
    payload = {"a": 15, "b": 25}
    expected_result = 40
    try:
        r = requests.post(f"{BASE_URL}/calc/add", json=payload, timeout=2)
        if r.status_code == 200:
            data = r.json()
            if data.get("result") == expected_result:
                log_pass("JSON Body Logic", f"-> 15 + 25 = {data.get('result')}")
                passed_tests += 1
            else:
                log_fail("JSON Body Logic", f"result={expected_result}", f"result={data.get('result')}")
        else:
            log_fail("JSON Body Logic", "Status 200", f"Status {r.status_code}")
    except Exception as e:
        log_fail("JSON Body Logic", "Valid JSON response", str(e))

    # ==========================================
    # TEST 5: Security / Headers (FAIL CASE)
    # ==========================================
    total_tests += 1
    try:
        # Sending wrong or missing token
        r = requests.post(f"{BASE_URL}/secure", headers={"Authorization": "wrong-token"}, timeout=2)
        if r.status_code == 401:
            log_pass("Auth Guard (Fail Case)", "-> Correctly rejected invalid token (401)")
            passed_tests += 1
        else:
            log_fail("Auth Guard (Fail Case)", "Status 401", f"Status {r.status_code}")
    except Exception as e:
        log_fail("Auth Guard (Fail Case)", "Response received", str(e))

    # ==========================================
    # TEST 6: Security / Headers (SUCCESS CASE)
    # ==========================================
    total_tests += 1
    try:
        # Sending correct token
        r = requests.post(f"{BASE_URL}/secure", headers={"Authorization": "secret-token-123"}, timeout=2)
        if r.status_code == 200:
            log_pass("Auth Guard (Success Case)", "-> Access granted with correct token")
            passed_tests += 1
        else:
            log_fail("Auth Guard (Success Case)", "Status 200", f"Status {r.status_code}")
    except Exception as e:
        log_fail("Auth Guard (Success Case)", "Response received", str(e))

    print("\n-------------------------------------------")
    if passed_tests == total_tests:
        print(f"{GREEN}ALL TESTS PASSED! ({passed_tests}/{total_tests}){RESET}")
        print("Framework responded correctly to all scenarios (Path, Query, Body, Header).")
    else:
        print(f"{RED}SOME TESTS FAILED! ({passed_tests}/{total_tests}){RESET}")

if __name__ == "__main__":
    try:
        run_tests()
    except requests.exceptions.ConnectionError:
        print(f"{RED}ERROR: Could not connect to the server!{RESET}")
        print(f"Please ensure the server is running at '{BASE_URL}'.")