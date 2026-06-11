CREATE TABLE investments (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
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
INSERT INTO employees (admin, name, password) VALUES(0, 'Jan Przykład', '4321');

-- ==================== Examples ====================

INSERT INTO investments (name, city, description) VALUES
('Słoneczne Tarasy', 'Warszawa', 'Nowoczesne osiedle blisko metra z widokiem na panoramę miasta.'),
('Zielony Żoliborz', 'Warszawa', 'Kameralny budynek otoczony zielenią i starodrzewiem.'),
('Wiślane Ogrody', 'Warszawa', 'Apartamenty tuż nad brzegiem Wisły z prywatną przystanią.'),
('Wawel View', 'Kraków', 'Prestiżowa lokalizacja w centrum Krakowa z widokiem na zamek.'),
('Parkowa Enklawa', 'Kraków', 'Idealne miejsce dla rodzin, tuż przy Parku Lotników.'),
('Podgórze Residence', 'Kraków', 'Industrialny styl połączony z nowoczesną architekturą.'),
('Odrzańskie Ogrody', 'Wrocław', 'Apartamenty z tarasami nad samą Odrą, blisko rynku.'),
('Krzyki Park', 'Wrocław', 'Spokojna okolica z doskonałym dojazdem do centrum i autostrady.'),
('Nowe Żerniki', 'Wrocław', 'Ekologiczne osiedle przyszłości z pełną infrastrukturą.');
-- ============================================================================
-- INWESTYCJA 1: Słoneczne Tarasy (ID: 1) - Warszawa
-- 23 Mieszkania (F), 10 Komórek (S), 15 Parkingów (P)
-- ============================================================================
INSERT INTO units (investment_id, typ, num, price, status) VALUES
-- Mieszkania (F)
(1, 'F', 101, 450000, 'S'), (1, 'F', 102, 520000, 'A'), (1, 'F', 103, 610000, 'A'), (1, 'F', 104, 480000, 'A'),
(1, 'F', 201, 460000, 'A'), (1, 'F', 202, 530000, 'S'), (1, 'F', 203, 620000, 'A'), (1, 'F', 204, 490000, 'A'),
(1, 'F', 301, 470000, 'A'), (1, 'F', 302, 540000, 'A'), (1, 'F', 303, 630000, 'A'), (1, 'F', 304, 500000, 'A'),
(1, 'F', 401, 480000, 'A'), (1, 'F', 402, 550000, 'A'), (1, 'F', 403, 640000, 'A'), (1, 'F', 404, 510000, 'A'),
(1, 'F', 501, 490000, 'A'), (1, 'F', 502, 560000, 'A'), (1, 'F', 503, 650000, 'A'), (1, 'F', 504, 520000, 'A'),
(1, 'F', 601, 700000, 'A'), (1, 'F', 602, 720000, 'A'), (1, 'F', 603, 850000, 'A'),
-- Komórki lokatorskie (S)
(1, 'S', 1, 15000, 'S'), (1, 'S', 2, 15000, 'A'), (1, 'S', 3, 16000, 'A'), (1, 'S', 4, 16000, 'A'), (1, 'S', 5, 17000, 'A'),
(1, 'S', 6, 17000, 'A'), (1, 'S', 7, 18000, 'A'), (1, 'S', 8, 18000, 'A'), (1, 'S', 9, 20000, 'A'), (1, 'S', 10, 20000, 'A'),
-- Miejsca parkingowe (P)
(1, 'P', 1, 35000, 'S'), (1, 'P', 2, 35000, 'A'), (1, 'P', 3, 35000, 'A'), (1, 'P', 4, 35000, 'A'), (1, 'P', 5, 35000, 'A'),
(1, 'P', 6, 40000, 'A'), (1, 'P', 7, 40000, 'A'), (1, 'P', 8, 40000, 'A'), (1, 'P', 9, 40000, 'A'), (1, 'P', 10, 40000, 'A'),
(1, 'P', 11, 45000, 'A'), (1, 'P', 12, 45000, 'A'), (1, 'P', 13, 45000, 'A'), (1, 'P', 14, 50000, 'A'), (1, 'P', 15, 50000, 'A');

-- ============================================================================
-- INWESTYCJA 2: Zielony Żoliborz (ID: 2) - Warszawa
-- 22 Mieszkania (F), 8 Komórek (S), 12 Parkingów (P)
-- ============================================================================
INSERT INTO units (investment_id, typ, num, price, status) VALUES
-- Mieszkania (F)
(2, 'F', 1, 510000, 'S'), (2, 'F', 2, 590000, 'A'), (2, 'F', 3, 680000, 'A'), (2, 'F', 4, 720000, 'A'),
(2, 'F', 5, 520000, 'A'), (2, 'F', 6, 600000, 'A'), (2, 'F', 7, 690000, 'A'), (2, 'F', 8, 730000, 'A'),
(2, 'F', 9, 530000, 'A'), (2, 'F', 10, 610000, 'A'), (2, 'F', 11, 700000, 'A'), (2, 'F', 12, 740000, 'A'),
(2, 'F', 13, 540000, 'A'), (2, 'F', 14, 620000, 'A'), (2, 'F', 15, 710000, 'A'), (2, 'F', 16, 750000, 'A'),
(2, 'F', 17, 550000, 'A'), (2, 'F', 18, 630000, 'A'), (2, 'F', 19, 720000, 'A'), (2, 'F', 20, 760000, 'A'),
(2, 'F', 21, 990000, 'A'), (2, 'F', 22, 1050000, 'A'),
-- Komórki lokatorskie (S)
(2, 'S', 101, 18000, 'A'), (2, 'S', 102, 18000, 'A'), (2, 'S', 103, 18000, 'A'), (2, 'S', 104, 18000, 'A'),
(2, 'S', 201, 19000, 'A'), (2, 'S', 202, 19000, 'A'), (2, 'S', 203, 19000, 'A'), (2, 'S', 204, 19000, 'A'),
-- Miejsca parkingowe (P)
(2, 'P', 1, 45000, 'A'), (2, 'P', 2, 45000, 'A'), (2, 'P', 3, 45000, 'A'), (2, 'P', 4, 45000, 'A'),
(2, 'P', 5, 45000, 'A'), (2, 'P', 6, 45000, 'A'), (2, 'P', 7, 50000, 'A'), (2, 'P', 8, 50000, 'A'),
(2, 'P', 9, 50000, 'A'), (2, 'P', 10, 55000, 'A'), (2, 'P', 11, 55000, 'A'), (2, 'P', 12, 60000, 'A');

-- ============================================================================
-- INWESTYCJA 3: Wiślane Ogrody (ID: 3) - Warszawa
-- 22 Mieszkania (F), 6 Komórek (S), 10 Parkingów (P)
-- ============================================================================
INSERT INTO units (investment_id, typ, num, price, status) VALUES
-- Mieszkania (F)
(3, 'F', 11, 550000, 'A'), (3, 'F', 12, 560000, 'A'), (3, 'F', 13, 570000, 'A'), (3, 'F', 14, 580000, 'A'),
(3, 'F', 21, 590000, 'A'), (3, 'F', 22, 600000, 'A'), (3, 'F', 23, 610000, 'A'), (3, 'F', 24, 620000, 'A'),
(3, 'F', 31, 630000, 'A'), (3, 'F', 32, 640000, 'A'), (3, 'F', 33, 650000, 'A'), (3, 'F', 34, 660000, 'A'),
(3, 'F', 41, 670000, 'A'), (3, 'F', 42, 680000, 'A'), (3, 'F', 43, 690000, 'A'), (3, 'F', 44, 700000, 'A'),
(3, 'F', 51, 750000, 'A'), (3, 'F', 52, 760000, 'A'), (3, 'F', 53, 770000, 'A'), (3, 'F', 54, 780000, 'A'),
(3, 'F', 61, 1200000, 'A'), (3, 'F', 62, 1350000, 'S'),
-- Komórki lokatorskie (S)
(3, 'S', 1, 20000, 'A'), (3, 'S', 2, 20000, 'A'), (3, 'S', 3, 20000, 'A'), (3, 'S', 4, 22000, 'A'), (3, 'S', 5, 22000, 'A'), (3, 'S', 6, 25000, 'A'),
-- Miejsca parkingowe (P)
(3, 'P', 1, 50000, 'A'), (3, 'P', 2, 50000, 'A'), (3, 'P', 3, 50000, 'A'), (3, 'P', 4, 50000, 'A'), (3, 'P', 5, 55000, 'A'),
(3, 'P', 6, 55000, 'A'), (3, 'P', 7, 55000, 'A'), (3, 'P', 8, 60000, 'A'), (3, 'P', 9, 60000, 'A'), (3, 'P', 10, 70000, 'A');

-- ============================================================================
-- INWESTYCJA 4: Wawel View (ID: 4) - Kraków
-- 22 Mieszkania (F), 5 Komórek (S), 8 Parkingów (P)
-- ============================================================================
INSERT INTO units (investment_id, typ, num, price, status) VALUES
-- Mieszkania (F)
(4, 'F', 1, 600000, 'A'), (4, 'F', 2, 610000, 'A'), (4, 'F', 3, 620000, 'A'), (4, 'F', 4, 630000, 'A'),
(4, 'F', 5, 700000, 'A'), (4, 'F', 6, 710000, 'A'), (4, 'F', 7, 720000, 'A'), (4, 'F', 8, 730000, 'A'),
(4, 'F', 9, 800000, 'A'), (4, 'F', 10, 810000, 'A'), (4, 'F', 11, 820000, 'A'), (4, 'F', 12, 830000, 'A'),
(4, 'F', 13, 900000, 'A'), (4, 'F', 14, 910000, 'A'), (4, 'F', 15, 920000, 'A'), (4, 'F', 16, 930000, 'A'),
(4, 'F', 17, 1000000, 'A'), (4, 'F', 18, 1010000, 'A'), (4, 'F', 19, 1020000, 'A'), (4, 'F', 20, 1030000, 'A'),
(4, 'F', 21, 1500000, 'S'), (4, 'F', 22, 1600000, 'A'),
-- Komórki lokatorskie (S)
(4, 'S', 1, 25000, 'A'), (4, 'S', 2, 25000, 'A'), (4, 'S', 3, 25000, 'A'), (4, 'S', 4, 30000, 'A'), (4, 'S', 5, 30000, 'A'),
-- Miejsca parkingowe (P)
(4, 'P', 1, 60000, 'A'), (4, 'P', 2, 60000, 'A'), (4, 'P', 3, 60000, 'A'), (4, 'P', 4, 65000, 'A'),
(4, 'P', 5, 65000, 'A'), (4, 'P', 6, 70000, 'A'), (4, 'P', 7, 70000, 'A'), (4, 'P', 8, 85000, 'A');

-- ============================================================================
-- INWESTYCJA 5: Parkowa Enklawa (ID: 5) - Kraków
-- 22 Mieszkania (F), 8 Komórek (S), 12 Parkingów (P)
-- ============================================================================
INSERT INTO units (investment_id, typ, num, price, status) VALUES
-- Mieszkania (F)
(5, 'F', 101, 390000, 'A'), (5, 'F', 102, 410000, 'A'), (5, 'F', 103, 420000, 'A'), (5, 'F', 104, 450000, 'A'),
(5, 'F', 201, 400000, 'A'), (5, 'F', 202, 420000, 'A'), (5, 'F', 203, 430000, 'A'), (5, 'F', 204, 460000, 'A'),
(5, 'F', 301, 410000, 'A'), (5, 'F', 302, 430000, 'A'), (5, 'F', 303, 440000, 'A'), (5, 'F', 304, 470000, 'A'),
(5, 'F', 401, 420000, 'A'), (5, 'F', 402, 440000, 'A'), (5, 'F', 403, 450000, 'A'), (5, 'F', 404, 480000, 'A'),
(5, 'F', 501, 430000, 'A'), (5, 'F', 502, 450000, 'A'), (5, 'F', 503, 460000, 'A'), (5, 'F', 405, 490000, 'A'),
(5, 'F', 505, 520000, 'A'), (5, 'F', 506, 550000, 'A'),
-- Komórki lokatorskie (S)
(5, 'S', 10, 12000, 'A'), (5, 'S', 11, 12000, 'A'), (5, 'S', 12, 12000, 'A'), (5, 'S', 13, 12000, 'A'),
(5, 'S', 14, 14000, 'A'), (5, 'S', 15, 14000, 'A'), (5, 'S', 16, 14000, 'A'), (5, 'S', 17, 15000, 'A'),
-- Miejsca parkingowe (P)
(5, 'P', 101, 30000, 'A'), (5, 'P', 102, 30000, 'A'), (5, 'P', 103, 30000, 'A'), (5, 'P', 104, 30000, 'A'),
(5, 'P', 105, 30000, 'A'), (5, 'P', 106, 32000, 'A'), (5, 'P', 107, 32000, 'A'), (5, 'P', 108, 32000, 'A'),
(5, 'P', 109, 35000, 'A'), (5, 'P', 110, 35000, 'A'), (5, 'P', 111, 35000, 'A'), (5, 'P', 112, 40000, 'A');

-- ============================================================================
-- INWESTYCJA 6: Podgórze Residence (ID: 6) - Kraków
-- 22 Mieszkania (F), 6 Komórek (S), 10 Parkingów (P)
-- ============================================================================
INSERT INTO units (investment_id, typ, num, price, status) VALUES
-- Mieszkania (F)
(6, 'F', 1, 420000, 'A'), (6, 'F', 2, 430000, 'A'), (6, 'F', 3, 440000, 'A'), (6, 'F', 4, 450000, 'A'),
(6, 'F', 5, 460000, 'A'), (6, 'F', 6, 470000, 'A'), (6, 'F', 7, 480000, 'A'), (6, 'F', 8, 490000, 'A'),
(6, 'F', 9, 500000, 'A'), (6, 'F', 10, 510000, 'A'), (6, 'F', 11, 520000, 'A'), (6, 'F', 12, 530000, 'A'),
(6, 'F', 13, 540000, 'A'), (6, 'F', 14, 550000, 'A'), (6, 'F', 15, 560000, 'A'), (6, 'F', 16, 570000, 'A'),
(6, 'F', 17, 580000, 'A'), (6, 'F', 18, 590000, 'A'), (6, 'F', 19, 600000, 'A'), (6, 'F', 20, 610000, 'A'),
(6, 'F', 21, 620000, 'A'), (6, 'F', 22, 630000, 'A'),
-- Komórki lokatorskie (S)
(6, 'S', 50, 13000, 'A'), (6, 'S', 51, 13000, 'A'), (6, 'S', 52, 13000, 'A'), (6, 'S', 53, 15000, 'A'), (6, 'S', 54, 15000, 'A'), (6, 'S', 55, 16000, 'A'),
-- Miejsca parkingowe (P)
(6, 'P', 201, 33000, 'A'), (6, 'P', 202, 33000, 'A'), (6, 'P', 203, 33000, 'A'), (6, 'P', 204, 36000, 'A'), (6, 'P', 205, 36000, 'A'),
(6, 'P', 206, 36000, 'A'), (6, 'P', 207, 38000, 'A'), (6, 'P', 208, 38000, 'A'), (6, 'P', 209, 42000, 'A'), (6, 'P', 210, 42000, 'A');

-- ============================================================================
-- INWESTYCJA 7: Odrzańskie Ogrody (ID: 7) - Wrocław
-- 22 Mieszkania (F), 8 Komórek (S), 12 Parkingów (P)
-- ============================================================================
INSERT INTO units (investment_id, typ, num, price, status) VALUES
-- Mieszkania (F)
(7, 'F', 101, 480000, 'A'), (7, 'F', 102, 490000, 'A'), (7, 'F', 103, 500000, 'A'), (7, 'F', 104, 510000, 'A'),
(7, 'F', 201, 520000, 'A'), (7, 'F', 202, 530000, 'A'), (7, 'F', 203, 540000, 'A'), (7, 'F', 204, 550000, 'A'),
(7, 'F', 301, 560000, 'A'), (7, 'F', 302, 570000, 'A'), (7, 'F', 303, 580000, 'A'), (7, 'F', 304, 590000, 'A'),
(7, 'F', 401, 600000, 'A'), (7, 'F', 402, 610000, 'A'), (7, 'F', 403, 620000, 'A'), (7, 'F', 404, 630000, 'A'),
(7, 'F', 501, 640000, 'A'), (7, 'F', 502, 650000, 'A'), (7, 'F', 503, 660000, 'A'), (7, 'F', 504, 670000, 'A'),
(7, 'F', 601, 800000, 'A'), (7, 'F', 602, 850000, 'A'),
-- Komórki lokatorskie (S)
(7, 'S', 1, 16000, 'A'), (7, 'S', 2, 16000, 'A'), (7, 'S', 3, 16000, 'A'), (7, 'S', 4, 17000, 'A'),
(7, 'S', 5, 17000, 'A'), (7, 'S', 6, 18000, 'A'), (7, 'S', 7, 18000, 'A'), (7, 'S', 8, 20000, 'A'),
-- Miejsca parkingowe (P)
(7, 'P', 1, 40000, 'A'), (7, 'P', 2, 40000, 'A'), (7, 'P', 3, 40000, 'A'), (7, 'P', 4, 42000, 'A'),
(7, 'P', 5, 42000, 'A'), (7, 'P', 6, 42000, 'A'), (7, 'P', 7, 45000, 'A'), (7, 'P', 8, 45000, 'A'),
(7, 'P', 9, 45000, 'A'), (7, 'P', 10, 50000, 'A'), (7, 'P', 11, 50000, 'A'), (7, 'P', 12, 55000, 'A');

-- ============================================================================
-- INWESTYCJA 8: Krzyki Park (ID: 8) - Wrocław
-- 22 Mieszkania (F), 6 Komórek (S), 10 Parkingów (P)
-- ============================================================================
INSERT INTO units (investment_id, typ, num, price, status) VALUES
-- Mieszkania (F)
(8, 'F', 1, 350000, 'A'), (8, 'F', 2, 360000, 'A'), (8, 'F', 3, 370000, 'A'), (8, 'F', 4, 380000, 'A'),
(8, 'F', 5, 390000, 'A'), (8, 'F', 6, 400000, 'A'), (8, 'F', 7, 410000, 'A'), (8, 'F', 8, 420000, 'A'),
(8, 'F', 9, 430000, 'A'), (8, 'F', 10, 440000, 'A'), (8, 'F', 11, 450000, 'A'), (8, 'F', 12, 460000, 'A'),
(8, 'F', 13, 470000, 'A'), (8, 'F', 14, 480000, 'A'), (8, 'F', 15, 490000, 'A'), (8, 'F', 16, 500000, 'A'),
(8, 'F', 17, 510000, 'A'), (8, 'F', 18, 520000, 'A'), (8, 'F', 19, 530000, 'A'), (8, 'F', 20, 540000, 'A'),
(8, 'F', 21, 550000, 'A'), (8, 'F', 22, 560000, 'A'),
-- Komórki lokatorskie (S)
(8, 'S', 301, 11000, 'A'), (8, 'S', 302, 11000, 'A'), (8, 'S', 303, 11000, 'A'), (8, 'S', 304, 12000, 'A'), (8, 'S', 305, 12000, 'A'), (8, 'S', 306, 13000, 'A'),
-- Miejsca parkingowe (P)
(8, 'P', 1, 28000, 'A'), (8, 'P', 2, 28000, 'A'), (8, 'P', 3, 28000, 'A'), (8, 'P', 4, 30000, 'A'), (8, 'P', 5, 30000, 'A'),
(8, 'P', 6, 30000, 'A'), (8, 'P', 7, 32000, 'A'), (8, 'P', 8, 32000, 'A'), (8, 'P', 9, 35000, 'A'), (8, 'P', 10, 35000, 'A');

-- ============================================================================
-- INWESTYCJA 9: Nowe Żerniki (ID: 9) - Wrocław
-- 27 Mieszkań (F), 10 Komórek (S), 15 Parkingów (P)
-- ============================================================================
INSERT INTO units (investment_id, typ, num, price, status) VALUES
-- Mieszkania (F)
(9, 'F', 101, 370000, 'A'), (9, 'F', 102, 380000, 'A'), (9, 'F', 103, 390000, 'A'), (9, 'F', 104, 400000, 'A'),
(9, 'F', 201, 381000, 'A'), (9, 'F', 202, 391000, 'A'), (9, 'F', 203, 401000, 'A'), (9, 'F', 204, 411000, 'A'),
(9, 'F', 301, 392000, 'A'), (9, 'F', 302, 402000, 'A'), (9, 'F', 303, 412000, 'A'), (9, 'F', 304, 422000, 'A'),
(9, 'F', 401, 403000, 'A'), (9, 'F', 402, 413000, 'A'), (9, 'F', 403, 423000, 'A'), (9, 'F', 404, 433000, 'A'),
(9, 'F', 501, 414000, 'A'), (9, 'F', 502, 424000, 'A'), (9, 'F', 503, 434000, 'A'), (9, 'F', 504, 444000, 'A'),
(9, 'F', 601, 500000, 'A'), (9, 'F', 602, 510000, 'A'), (9, 'F', 603, 520000, 'A'), (9, 'F', 604, 530000, 'A'),
(9, 'F', 701, 600000, 'A'), (9, 'F', 702, 610000, 'A'), (9, 'F', 703, 620000, 'A'),
-- Komórki lokatorskie (S)
(9, 'S', 1, 14000, 'A'), (9, 'S', 2, 14000, 'A'), (9, 'S', 3, 14000, 'A'), (9, 'S', 4, 14000, 'A'), (9, 'S', 5, 15000, 'A'),
(9, 'S', 6, 15000, 'A'), (9, 'S', 7, 15000, 'A'), (9, 'S', 8, 16000, 'A'), (9, 'S', 9, 16000, 'A'), (9, 'S', 10, 18000, 'A'),
-- Miejsca parkingowe (P)
(9, 'P', 50, 32000, 'A'), (9, 'P', 51, 32000, 'A'), (9, 'P', 52, 32000, 'A'), (9, 'P', 53, 32000, 'A'), (9, 'P', 54, 32000, 'A'),
(9, 'P', 55, 34000, 'A'), (9, 'P', 56, 34000, 'A'), (9, 'P', 57, 34000, 'A'), (9, 'P', 58, 34000, 'A'), (9, 'P', 59, 34000, 'A'),
(9, 'P', 60, 36000, 'A'), (9, 'P', 61, 36000, 'A'), (9, 'P', 62, 36000, 'A'), (9, 'P', 63, 40000, 'A'), (9, 'P', 64, 40000, 'A');
