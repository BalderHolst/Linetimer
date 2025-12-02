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

    const resp = await get_times();
    if (!resp) return;

    const selected_group = resp.current_group;
    delete resp.current_group;

    if (!resp) return;

    for (const [i, [name, times]] of Object.entries(resp).entries()) {

        const id = `${name}-table`;

        // Remove if it exists
        let table_container = document.getElementById(id);
        if (!table_container) {
            table_container = document.createElement('div')
            table_container.id = id
            table_container.classList.add("group-table")

            table_container.addEventListener('click', function () {
                console.log(`Selected group: ${name}`);
                fetch(`/select_group/${name}`, { method: 'POST' })
            });

            let title = document.createElement('h2');
            title.innerText = name

            table_container.appendChild(title)
        }

        if (name == selected_group) {
            table_container.classList.add("selected")
        } else {
            table_container.classList.remove("selected")
        }

        // Remove old table if it exists
        let old_table = table_container.querySelector(':scope > table');
        if (old_table) table_container.removeChild(old_table);

        let table = document.createElement('table');
        const header = document.createElement('tr');
        header.innerHTML = '<th>Lap</th><th>Time</th>';
        table.appendChild(header);

        if (times.length > 0) table_container.appendChild(table)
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
