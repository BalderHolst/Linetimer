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
            resp = requests.get(url, timeout=20)
            data = resp.json()
        except Exception as e:
            print(f"Error fetching '{url}': {e}", file=sys.stderr)
            continue

        for lap in data['laps']:
            group_times = TIMES[current_group]

            if len(group_times) == 0:
                group_times.append(lap)
                continue

            if lap['end_us'] > group_times[-1]['end_us']:
                group_times.append(lap)
            else:
                for i, t in enumerate(group_times):
                    if t['id'] == lap['id']:
                        group_times[i] = lap

            TIMES[current_group] = group_times


        with open(TIMES_FILE, 'w') as f:
            json.dump(TIMES, f, indent=4)

        time.sleep(1.0)

thread = threading.Thread(target=update_times)
thread.daemon = True
thread.start()

def html_list(items):
    return "<ul>" + "".join(f"<li>{item}</li>" for item in items) + "</ul>"

def html_table(rows: list[list[str]]):
    table_rows = ""
    for row in rows:
        table_rows += "<tr>" + "".join(f"<td>{cell}</td>" for cell in row) + "</tr>"
    return "<table>" + table_rows + "</table>"

def html_page(title):
    return                          \
    "<html>"                        \
    "   <head>"                     \
   f"       <title>{title}</title>" \
   f"       <link rel=\"stylesheet\" href=\"{url_for('static', filename='main.css')}\">" \
    "   </head>"                    \
    "    <body>"                    \
   f"        <h1>{title}</h1>"      \
   f"        <div id=times></div>"  \
   f"        <script src=\"{url_for('static', filename='main.js')}\"></script>" \
    "    </body>"                   \
    "</html>"

def get_laps() -> list[list[Lap]]:
    start = 0

    groups = []

    for i, _ in enumerate(GROUPS):
        laps = []
        for t in TIMES[i]:
            end = t["end_us"]
            lap_time = end - start
            laps.append(Lap(n=t["id"], time_us=lap_time))
            start = end

        groups.append(laps)

    return groups

@app.route('/times')
def times():
    l = {}

    all_laps = get_laps()

    for i, group_laps in enumerate(all_laps):
        group_dicts = []
        for lap in group_laps:
            group_dicts.append(lap.__dict__)

        l[GROUPS[i]] = (group_dicts)

    l["current_group"] = GROUPS[current_group]

    return l

@app.route('/')
def index():
    print(TIMES)

    s = html_page("PICO Dashboard")
    return s

if __name__ == '__main__':
    app.run(debug=True)
