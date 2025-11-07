import requests
import time

SERVER_URL = "192.168.4.1"

def send_cmd(endpoint) -> dict | None:
    try:
        response = requests.get(f"http://{SERVER_URL}/{endpoint}")
        data = response.json()
        return data
    except Exception as e:
        print(f"An error occurred: {e}")
        return None

def main():
    send_cmd("reset")
    while True:
        data = send_cmd("times")
        if not data: continue
        print(f"\nCurrent Lap: {data['current_lap']}")

        for lap in data["laps"]:
            print(f"    Lap {lap['id']}: {(lap['time_us'] * 1e-6)}s")

        time.sleep(1)


if __name__ == "__main__":
    main()
