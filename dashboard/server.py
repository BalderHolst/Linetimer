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

if 'PICO_IP' in os.environ:
    PICO_IP = os.environ['PICO_IP']

TIMES_ENDPOINT = "times"

TIMES_FILE = "times/times.json"
TIMES = []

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
            resp = requests.get(url, timeout=5)
            data = resp.json()
        except Exception as e:
            print(f"Error fetching '{url}': {e}", file=sys.stderr)

        for lap in data['laps']:

            if len(TIMES) == 0:
                TIMES.append(lap)
                continue

            if lap['end_us'] > TIMES[-1]['end_us']:
                TIMES.append(lap)
            else:
                for i, time in enumerate(TIMES):
                    if time['id'] == lap['id']:
                        TIMES[i] = lap


        with open(TIMES_FILE, 'w') as f:
            json.dump(TIMES, f, indent=4)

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
    "   </head>"                    \
    "    <body>"                    \
   f"        <h1>{title}</h1>"      \
   f"        <div id=times></div>"  \
   f"        <script src=\"{url_for('static', filename='main.js')}\"></script>" \
    "    </body>"                   \
    "</html>"

def get_laps() -> list[Lap]:
    global TIMES
    start = 0
    laps = []

    for t in TIMES:
        end = t["end_us"]
        lap_time = end - start
        laps.append(Lap(n=t["id"], time_us=lap_time))
        start = end

    return laps

@app.route('/times')
def times():
    return json.dumps([l.__dict__ for l in get_laps()])

@app.route('/')
def index():
    print(TIMES)

    s = html_page("PICO Dashboard")
    return s

if __name__ == '__main__':
    app.run(debug=True)
