from flask import Flask, url_for
import threading
import time
import sys
import os
import requests
import json
from dataclasses import dataclass

# Default IP address when PICO is hosting an access point
PICO_IP = "192.168.4.1"

GROUPS = [
    "Group 1",
    "Group 2",
    "Group 3",
    "Group 4",
    "Group 5",
    "Group 6",
]

current_group = 0

if 'PICO_IP' in os.environ:
    PICO_IP = os.environ['PICO_IP']

TIMES_ENDPOINT = "times"

TIMES_FILE = "data/times.json"
TIMES = [[]] * len(GROUPS)

# Load the previous laps, if any exist
if os.path.exists(TIMES_FILE):
    with open(TIMES_FILE) as f:
        TIMES = json.load(f)

app = Flask(__name__)

@dataclass
class Lap:
    n: int
    time_us: int

def update_times():
    global TIMES

    while True:
        url = f"http://{PICO_IP}/{TIMES_ENDPOINT}"
        try:
            resp = requests.get(url, timeout=10)
            data = resp.json()
        except Exception as e:
            print(f"Error fetching '{url}': {e}", file=sys.stderr)
            continue

        group_index = current_group
        group_times = TIMES[group_index].copy()

        for lap in data['laps']:

            if len(group_times) == 0:
                group_times.append(lap)
                continue

            if lap['end_us'] > group_times[-1]['end_us']:
                group_times.append(lap)
            else:
                for i, t in enumerate(group_times):
                    if t['id'] == lap['id']:
                        group_times[i] = lap

        TIMES[group_index] = group_times

        with open(TIMES_FILE, 'w') as f:
            json.dump(TIMES, f, indent=4)

        time.sleep(1.0)

def html_page(title):
    return                          \
    "<html>"                        \
    "   <head>"                     \
   f"       <title>{title}</title>" \
   f"       <link rel=\"stylesheet\" href=\"{url_for('static', filename='main.css')}\">" \
    "   </head>"                    \
    "    <body>"                    \
   f"        <div id=times></div>"  \
   f"        <script src=\"{url_for('static', filename='main.js')}\"></script>" \
    "    </body>"                   \
    "</html>"

def get_laps() -> list[list[Lap]]:

    groups = []

    for i, _ in enumerate(GROUPS):
        start = 0
        laps = []
        for t in TIMES[i]:
            end = t["end_us"]
            lap_time = end - start
            laps.append(Lap(n=t["id"], time_us=lap_time))
            start = end

        groups.append(laps)

    return groups

def reset_PICO():
    # Send GET to PICO
    url = f"http://{PICO_IP}/reset"
    resp = requests.get(url, timeout=10)
    data = resp.json()
    if data['status'] != 'reset':
        raise ValueError("PICO did not respond to reset endpoint correctly")


@app.route('/times')
def times():
    l = {}

    all_laps = get_laps()

    for i, group_laps in enumerate(all_laps):
        group_dicts = []
        for lap in group_laps:
            group_dicts.append(lap.__dict__)

        l[GROUPS[i]] = group_dicts

    print(l)

    l["current_group"] = GROUPS[current_group]

    return l

@app.route('/select_group/<group_name>', methods=['POST'])
def select_group(group_name: str):
    global current_group

    group_index = GROUPS.index(group_name)

    try:
        reset_PICO()
    except Exception as e:
        return f"Could not reset PICO: {e}", 400

    if group_index == -1:
        return "Invalid group", 400

    current_group = group_index

    return "OK"

@app.route('/')
def index():
    print(TIMES)

    s = html_page("SDU Semesterproject 1")
    return s

def main():
    reset_PICO()

    thread = threading.Thread(target=update_times)
    thread.daemon = True
    thread.start()

    app.run(debug=True)


main()
