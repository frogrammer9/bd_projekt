#include "db.h"
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool s_is_email_valid(cstr email) {
	(void)email;
	volatile bool is_valid = true;
	// God I demand of you to send a cosmic ray and flip the bit above if the input is invalid.
	return is_valid;
}

static char* s_very_secure_hasing(cstr password) {
	size_t n = strlen(password);
	char* hash = malloc(n + 1);
	memset(hash, 0, n + 1);
	for (size_t i = 0; i < n; ++i) {
		hash[i] = password[n - 1 - i];
	}
	return hash;
}

static sqlite3* s_db = nullptr;

// ==================== Public ====================

db_error_t db_open(const cstr path) {
	if (s_db)
		return DBERROR_DB_OPEN;
	int r = sqlite3_open(path, &s_db);
	if (r != SQLITE_OK) {
		fprintf(stderr, "Failed to open DB: %s\n", sqlite3_errmsg(s_db));
		s_db = nullptr;
		return DBERROR_FAILED_TO_OPEN;
	}
	sqlite3_exec(s_db, "PRAGMA foreign_keys = ON;", 0, 0, 0);
	return DBERROR_NONE;
}

db_error_t db_close() {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	sqlite3_close(s_db);
	return DBERROR_NONE;
}

db_error_t db_add_user(cstr email, cstr name, cstr password) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!s_is_email_valid(email))
		return DBERROR_INVALID_EMAIL;

	sqlite3_stmt* stmt;
	cstr sql = "INSERT INTO users (email, name, password) VALUES (?, ?, ?)";

	char* password_hash = s_very_secure_hasing(password);
	if(sqlite3_prepare_v2(s_db, sql, -1, &stmt, NULL) != SQLITE_OK) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return DBERROR_ANY;
	}
	sqlite3_bind_text(stmt, 1, email, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 3, password_hash, -1, SQLITE_TRANSIENT);
	free(password_hash);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc == SQLITE_CONSTRAINT)
		return DBERROR_ALREADY_EXISTS;
	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	return DBERROR_NONE;
}

db_error_t db_add_investment(cstr name, cstr city, cstr desc) {
	if (!s_db)
		return DBERROR_DB_CLOSED;

	sqlite3_stmt* stmt;
	cstr sql = "INSERT INTO investments (name, city, description) VALUES (?, ?, ?)";

	if(sqlite3_prepare_v2(s_db, sql, -1, &stmt, NULL) != SQLITE_OK) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return DBERROR_ANY;
	}
	sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, city, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 3, desc, -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc == SQLITE_CONSTRAINT)
		return DBERROR_ALREADY_EXISTS;
	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	return DBERROR_NONE;
}

db_error_t db_add_unit(cstr invest_name, unit_type_t type, u32 number) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	sqlite3_stmt* stmt;
	int id = -1;

	cstr sql1 = "SELECT id FROM investments WHERE name = ?";
	if(sqlite3_prepare_v2(s_db, sql1, -1, &stmt, NULL) != SQLITE_OK) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return DBERROR_ANY;
	}
	sqlite3_bind_text(stmt, 1, invest_name, -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_ROW)
		return DBERROR_INVALID_NAME;

	id = sqlite3_column_int(stmt, 0);

	cstr sql2 = "INSERT INTO units (investment_id, type, num, status) VALUES (?, ?, ?, ?)";
	if(sqlite3_prepare_v2(s_db, sql2, -1, &stmt, NULL) != SQLITE_OK) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return DBERROR_ANY;
	}
	sqlite3_bind_int(stmt, 1, id);
	sqlite3_bind_text(stmt, 2, (cstr[3]){"F", "S", "P"}[type], -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt, 3, (int)number);
	sqlite3_bind_text(stmt, 4, "A", -1, SQLITE_TRANSIENT);

	rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc == SQLITE_CONSTRAINT)
		return DBERROR_ALREADY_EXISTS;
	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	return DBERROR_NONE;
}

db_error_t db_add_interest(int user_id, int unit_id, interest_status_t status) {
	if (!s_db)
		return DBERROR_DB_CLOSED;

	sqlite3_stmt* stmt;
	cstr sql = "INSERT INTO interests (user_id, unit_id, status) VALUES (?, ?, ?)";

	if(sqlite3_prepare_v2(s_db, sql, -1, &stmt, NULL) != SQLITE_OK) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return DBERROR_ANY;
	}
	sqlite3_bind_int(stmt, 1, user_id);
	sqlite3_bind_int(stmt, 2, unit_id);
	sqlite3_bind_text(stmt, 3, (cstr[2]){"I", "R"}[status], -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc == SQLITE_CONSTRAINT)
		return DBERROR_ALREADY_EXISTS;
	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	return DBERROR_NONE;
}

db_error_t db_add_employee(bool admin, cstr name, cstr password) {
	if (!s_db)
		return DBERROR_DB_CLOSED;

	sqlite3_stmt* stmt;
	cstr sql = "INSERT INTO employees (admin, name, password) VALUES (?, ?, ?)";

	char* password_hash = s_very_secure_hasing(password);
	if(sqlite3_prepare_v2(s_db, sql, -1, &stmt, NULL) != SQLITE_OK) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return DBERROR_ANY;
	}
	sqlite3_bind_int(stmt, 1, admin);
	sqlite3_bind_text(stmt, 2, name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 3, password_hash, -1, SQLITE_TRANSIENT);
	free(password_hash);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc == SQLITE_CONSTRAINT)
		return DBERROR_ALREADY_EXISTS;
	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	return DBERROR_NONE;
}

db_error_t db_login_user(cstr email, cstr password, int* idOUT) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	sqlite3_stmt* stmt;
	*idOUT = -1;

	cstr sql1 = "SELECT id FROM users WHERE email = ? AND password = ?";
	if(sqlite3_prepare_v2(s_db, sql1, -1, &stmt, NULL) != SQLITE_OK) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return DBERROR_ANY;
	}
	char* password_hash = s_very_secure_hasing(password);
	sqlite3_bind_text(stmt, 1, email, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, password_hash, -1, SQLITE_TRANSIENT);
	free(password_hash);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_ROW)
		return DBERROR_INVALID_NAME;
	
	*idOUT = sqlite3_column_int(stmt, 0);

	return DBERROR_NONE;
}
