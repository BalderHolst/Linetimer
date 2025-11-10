async function get_times() {
    return await fetch('/times')
        .then(response => {
            if (!response.ok) {
                throw new Error('Network response was not ok');
            }
            return response.json(); // parse JSON
        })
        .catch(error => {
            console.error('Fetch error:', error);
            return null
        });
}

async function update_times() {
    const root = document.getElementById('times');

    const times = await get_times();

    if (!times) return;

    // Remove if it exists
    {
        const table = root.querySelector('table');
        if (table) {
            root.removeChild(table);
        }
    }

    const table = document.createElement('table');
    const header = document.createElement('tr');
    header.innerHTML = '<th>Time</th><th>Description</th>';
    table.appendChild(header);
    root.appendChild(table);

    let start_us = 0

    for (const lap of times) {
        const time = `${(lap.time_us / 1_000_000).toFixed(3)}s`;
        const row = document.createElement('tr');
        row.innerHTML = `<td>${lap.n}</td><td>${time}</td>`;
        table.appendChild(row);
    }

}


setInterval(update_times, 500);
