CREATE TABLE investments (
    id INTEGER PRIMARY KEY AUTOINCREMENT,sql
    name TEXT NOT NULL UNIQUE,
    city TEXT NOT NULL,
    description TEXT,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP
);

CREATE TABLE units (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    investment_id INTEGER NOT NULL,
    typ TEXT NOT NULL CHECK (typ IN ('F', 'S', 'P')), -- (flat / storage / parking)
    num INTEGER NOT NULL,
    price INTEGER NOT NULL CHECK (price >= 0),
    status TEXT NOT NULL DEFAULT 'A' CHECK (status IN ('A', 'S')), -- (available / sold)

	FOREIGN KEY (investment_id) 
		REFERENCES investments(id)
		ON DELETE CASCADE,
	UNIQUE(investment_id, num, typ)
);

CREATE TABLE users (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    email TEXT NOT NULL UNIQUE,
    name TEXT,
    password TEXT NOT  NULL
);

CREATE TABLE interests (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    user_id INTEGER NOT NULL,
    unit_id INTEGER NOT NULL,
    status TEXT NOT NULL DEFAULT 'I' CHECK (status IN ('I', 'R')), -- (interest / reserved)
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,

	FOREIGN KEY (user_id)
		REFERENCES users(id)
		ON DELETE CASCADE,
    FOREIGN KEY (unit_id)
		REFERENCES units(id)
		ON DELETE CASCADE,

	UNIQUE(user_id, unit_id)
);

CREATE UNIQUE INDEX idx_one_reservation_per_unit
ON interests(unit_id)
WHERE status = 'R';

CREATE TABLE employees (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
	admin INTEGER NOT NULL DEFAULT 0 CHECK (admin IN (0, 1)),
    name TEXT,
    password TEXT NOT NULL
);

CREATE TABLE user_sessions (
    token TEXT PRIMARY KEY,
    user_id INTEGER UNIQUE NOT NULL,
    expires_at DATETIME NOT NULL,

    FOREIGN KEY (user_id)
		REFERENCES users(id)
		ON DELETE CASCADE
);

CREATE TABLE employee_sessions (
    token TEXT PRIMARY KEY,
    employee_id INTEGER UNIQUE NOT NULL,
    expires_at DATETIME NOT NULL,

    FOREIGN KEY (employee_id)
		REFERENCES employees(id)
		ON DELETE CASCADE
);

INSERT INTO employees (admin, name, password) VALUES(1, 'root', 'toor');

-- ==================== Examples ====================
INSERT INTO investments (name, city, description) VALUES('Berdychowo', 'Wrocław', 'Dziura zabita dechami');
INSERT INTO investments (name, city, description) VALUES('Krzyki', 'Wrocław', 'AAAAAAAAAAAAAAAAAAAAAAAAA');
INSERT INTO investments (name, city, description) VALUES('Wrzeszcz', 'Gdańsk', 'AAAAAAAAAAAAAAAAAAAAAAAA');
INSERT INTO investments (name, city, description) VALUES('Pałac', 'Gołańcz', 'Remont kosztował 2mln xddd');

INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'F', 1, 1234, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'F', 2, 1234, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'F', 3, 1234, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'F', 4, 1234, 'S');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'F', 5, 1234, 'A');

INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'P', 1, 10, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'P', 2, 10, 'S');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'P', 3, 10, 'A');

INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'S', 1, 10, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'S', 2, 10, 'S');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Krzyki'), 'S', 3, 10, 'A');


INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'F', 1, 1234, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'F', 2, 1234, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'F', 3, 1234, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'F', 4, 1234, 'S');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'F', 5, 1234, 'A');

INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'P', 1, 10, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'P', 2, 10, 'S');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'P', 3, 10, 'A');

INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'S', 1, 10, 'A');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'S', 2, 10, 'S');
INSERT INTO units (investment_id, typ, num, price, status) VALUES((SELECT id FROM investments WHERE name = 'Wrzeszcz'), 'S', 3, 10, 'A');
