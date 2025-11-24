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

    const all_times = await get_times();

    if (!all_times) return;

    for (const [name, times] of Object.entries(all_times)) {
        const id = `${name}-table`;

        // Remove if it exists
        {
            const table = document.getElementById(id);
            if (table) root.removeChild(table);
        }

        let table_container = document.createElement('div')
        table_container.id = id
        table_container.classList.add("group-table")

        let title = document.createElement('h2');
        title.innerText = name

        let table = document.createElement('table');
        const header = document.createElement('tr');
        header.innerHTML = '<th>Time</th><th>Description</th>';
        table.appendChild(header);

        table_container.appendChild(title)
        table_container.appendChild(table)
        root.appendChild(table_container);

        let start_us = 0

        for (const lap of times) {
                const time = `${(lap.time_us / 1_000_000).toFixed(3)}s`;
                const row = document.createElement('tr');
                row.innerHTML = `<td>${lap.n}</td><td>${time}</td>`;
                table.appendChild(row);
            }
    }
}


setInterval(update_times, 500);
