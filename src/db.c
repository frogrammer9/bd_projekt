#include "db.h"
#include "html.h"
#include <sqlite3.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <uuid/uuid.h>

#define DB_STMT(stmt, sql)                                                                                                       \
	do {                                                                                                                         \
		if (sqlite3_prepare_v2(s_db, sql, -1, &stmt, NULL) != SQLITE_OK) {                                                       \
			fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));                                                \
			return DBERROR_ANY;                                                                                                  \
		}                                                                                                                        \
	} while (0)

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

static void s_clean_stale_sessions() {
	sqlite3_stmt* stmt;
	if (sqlite3_prepare_v2(s_db, "DELETE FROM user_sessions WHERE expires_at < datetime('now')", -1, &stmt, ((void*)0)) != 0) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return;
	}
	if (sqlite3_prepare_v2(s_db, "DELETE FROM employee_sessions WHERE expires_at < datetime('now')", -1, &stmt, ((void*)0)) !=
		0) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return;
	}

	sqlite3_step(stmt);
	sqlite3_finalize(stmt);
}

// ==================== Public ====================

int db_verify_user_token(token_t token) {
	sqlite3_stmt* stmt;
	s_clean_stale_sessions();
	DB_STMT(stmt, "SELECT user_id FROM user_sessions WHERE token = ? AND expires_at > datetime('now')");
	sqlite3_bind_text(stmt, 1, token, -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);

	if (rc != SQLITE_ROW) {
		sqlite3_finalize(stmt);
		return -1;
	}

	int user_id = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);
	return user_id;
}

bool db_verify_employee_token(token_t token, bool admin) {
	sqlite3_stmt* stmt;

	s_clean_stale_sessions();
	DB_STMT(stmt, "SELECT 1 "
				  "FROM employee_sessions es "
				  "WHERE es.token = ? "
				  "AND es.expires_at > datetime('now') "
				  "AND (? = 0 OR EXISTS (SELECT 1 "
				  "	FROM employees e "
				  "	WHERE e.id = es.employee_id AND e.admin = 1 "
				  "))");
	sqlite3_bind_text(stmt, 1, token, -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt, 2, (admin) ? 1 : 0);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_ROW)
		return false;
	return true;
}

cstr dberror_stringify(db_error_t err) {
	static cstr errstrings[] = {
		"DBERROR_NONE",
		"DBERROR_ANY",
		"DBERROR_DB_OPEN",
		"DBERROR_DB_CLOSED",
		"DBERROR_FAILED_TO_OPEN",
		"DBERROR_DB_IS_RO",
		"DBERROR_INVALID_EMAIL",
		"DBERROR_ALREADY_EXISTS",
		"DBERROR_INVALID_NAME",
		"DBERROR_DOES_NOT_EXIST",
		"DBERROR_NO_VALID_SESSION",
		"DBERROR_NO_SUCH_ENTRY",
	};
	return errstrings[err];
}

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
	DB_STMT(stmt, "INSERT INTO users (email, name, password) VALUES (?, ?, ?)");

	char* password_hash = s_very_secure_hasing(password);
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

	printf("Added user: %s\n", email);
	return DBERROR_NONE;
}

db_error_t db_add_investment(cstr name, cstr city, cstr desc, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, false)) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "INSERT INTO investments (name, city, description) VALUES (?, ?, ?)");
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

db_error_t db_add_unit(cstr invest_name, unit_type_t type, u32 number, u32 price, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, false)) {
		return DBERROR_NO_VALID_SESSION;
	}
	int id = -1;

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "SELECT id FROM investments WHERE name = ?");
	sqlite3_bind_text(stmt, 1, invest_name, -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);

	if (rc != SQLITE_ROW) {
		sqlite3_finalize(stmt);
		return DBERROR_INVALID_NAME;
	}

	id = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);

	DB_STMT(stmt, "INSERT INTO units (investment_id, typ, num, price, status) VALUES (?, ?, ?, ?, ?)");
	sqlite3_bind_int(stmt, 1, id);
	sqlite3_bind_text(stmt, 2, (cstr[3]){"F", "S", "P"}[type], -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt, 3, (int)number);
	sqlite3_bind_int(stmt, 4, (int)price);
	sqlite3_bind_text(stmt, 5, "A", -1, SQLITE_TRANSIENT);

	rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc == SQLITE_CONSTRAINT)
		return DBERROR_ALREADY_EXISTS;
	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	return DBERROR_NONE;
}

db_error_t db_add_interest(int unit_id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	int user_id = -1;
	if ((user_id = db_verify_user_token(token)) == -1) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "INSERT INTO interests (user_id, unit_id, status) VALUES (?, ?, 'I')");
	sqlite3_bind_int(stmt, 1, user_id);
	sqlite3_bind_int(stmt, 2, unit_id);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc == SQLITE_CONSTRAINT)
		return DBERROR_ALREADY_EXISTS;
	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	return DBERROR_NONE;
}

db_error_t db_add_reservation(int user_id, int unit_id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, false)) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "INSERT INTO interests (user_id, unit_id, status) VALUES (?, ?, 'R')");
	sqlite3_bind_int(stmt, 1, user_id);
	sqlite3_bind_int(stmt, 2, unit_id);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc == SQLITE_CONSTRAINT)
		return DBERROR_ALREADY_EXISTS;
	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	return DBERROR_NONE;
}

db_error_t db_add_employee(bool admin, cstr name, cstr password, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, true)) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "INSERT INTO employees (admin, name, password) VALUES (?, ?, ?)");

	char* password_hash = s_very_secure_hasing(password);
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

db_error_t db_login_user(cstr email, cstr password, token_t* tokenOUT) {
	if (!s_db)
		return DBERROR_DB_CLOSED;

	int user_id = -1;
	s_clean_stale_sessions();

	sqlite3_stmt* stmt;

	DB_STMT(stmt, "SELECT id FROM users WHERE email = ? AND password = ?");

	char* hash = s_very_secure_hasing(password);

	sqlite3_bind_text(stmt, 1, email, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, hash, -1, SQLITE_TRANSIENT);
	free(hash);

	int rc = sqlite3_step(stmt);
	if (rc != SQLITE_ROW) {
		sqlite3_finalize(stmt);
		return DBERROR_DOES_NOT_EXIST;
	}
	user_id = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);

	uuid_t uuid;
	uuid_generate(uuid);
	char token[37];
	uuid_unparse_lower(uuid, token);
	DB_STMT(stmt, "INSERT INTO user_sessions (user_id, token, expires_at) "
				  "VALUES (?, ?, datetime('now', '+1 hour')) "
				  "ON CONFLICT(user_id) DO UPDATE SET "
				  "token = excluded.token, "
				  "expires_at = excluded.expires_at");

	sqlite3_bind_int(stmt, 1, user_id);
	sqlite3_bind_text(stmt, 2, token, -1, SQLITE_TRANSIENT);

	rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	strcpy(*tokenOUT, token);

	printf("User %s logged in\n", email);
	return DBERROR_NONE;
}

db_error_t db_login_employee(int id, cstr password, token_t* tokenOUT) {
	if (!s_db)
		return DBERROR_DB_CLOSED;

	int employee_id = -1;
	s_clean_stale_sessions();

	sqlite3_stmt* stmt;

	DB_STMT(stmt, "SELECT id FROM employees WHERE id = ? AND password = ?");

	char* hash = s_very_secure_hasing(password);
	sqlite3_bind_int(stmt, 1, id);
	sqlite3_bind_text(stmt, 2, hash, -1, SQLITE_TRANSIENT);
	free(hash);

	int rc = sqlite3_step(stmt);
	if (rc != SQLITE_ROW) {
		sqlite3_finalize(stmt);
		return DBERROR_DOES_NOT_EXIST;
	}
	employee_id = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);

	uuid_t uuid;
	uuid_generate(uuid);
	char token[37];
	uuid_unparse_lower(uuid, token);
	DB_STMT(stmt, "INSERT INTO employee_sessions (employee_id, token, expires_at) "
				  "VALUES (?, ?, datetime('now', '+1 hour')) "
				  "ON CONFLICT(employee_id) DO UPDATE SET "
				  "token = excluded.token, "
				  "expires_at = excluded.expires_at");

	sqlite3_bind_int(stmt, 1, employee_id);
	sqlite3_bind_text(stmt, 2, token, -1, SQLITE_TRANSIENT);

	rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;

	strcpy(*tokenOUT, token);
	return DBERROR_NONE;
}

db_error_t db_employee_make_admin(int id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, true))
		return DBERROR_NO_VALID_SESSION;
	sqlite3_stmt* stmt;
	DB_STMT(stmt, "UPDATE employees SET admin = 1 WHERE id = ?");
	sqlite3_bind_int(stmt, 1, id);
	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	return DBERROR_NONE;
}

db_error_t db_employee_unmake_admin(int id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, true))
		return DBERROR_NO_VALID_SESSION;
	sqlite3_stmt* stmt;
	DB_STMT(stmt, "UPDATE employees SET admin = 0 WHERE id = ?");
	sqlite3_bind_int(stmt, 1, id);
	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	return DBERROR_NONE;
}

db_error_t db_remove_user(token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	int id = -1;
	if ((id = db_verify_user_token(token)) == -1) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "DELETE FROM users WHERE id = ?");
	sqlite3_bind_int(stmt, 1, id);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	if (sqlite3_changes(s_db) == 0)
		return DBERROR_NO_SUCH_ENTRY;
	return DBERROR_NONE;
}

db_error_t db_remove_employee(int id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, true)) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "DELETE FROM employees WHERE id = ?");
	sqlite3_bind_int(stmt, 1, id);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	if (sqlite3_changes(s_db) == 0)
		return DBERROR_NO_SUCH_ENTRY;
	return DBERROR_NONE;
}

db_error_t db_remove_investment(cstr name, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, true)) {
		return DBERROR_NO_VALID_SESSION;
	}
	sqlite3_stmt* stmt;
	DB_STMT(stmt, "DELETE FROM investments WHERE name = ?");
	sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	if (sqlite3_changes(s_db) == 0)
		return DBERROR_NO_SUCH_ENTRY;
	return DBERROR_NONE;
}

db_error_t db_remove_unit(int id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, true)) {
		return DBERROR_NO_VALID_SESSION;
	}
	sqlite3_stmt* stmt;
	DB_STMT(stmt, "DELETE FROM units WHERE id = ?");
	sqlite3_bind_int(stmt, 1, id);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	if (sqlite3_changes(s_db) == 0)
		return DBERROR_NO_SUCH_ENTRY;
	return DBERROR_NONE;
}

db_error_t db_remove_interest(int unit_id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	int id = -1;
	if ((id = db_verify_user_token(token)) == -1) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "DELETE FROM interests WHERE user_id = ? AND unit_id = ?");
	sqlite3_bind_int(stmt, 1, id);
	sqlite3_bind_int(stmt, 2, unit_id);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	if (sqlite3_changes(s_db) == 0)
		return DBERROR_NO_SUCH_ENTRY;
	return DBERROR_NONE;
}

db_error_t db_reserve_unit(int unit_id, int user_id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, false)) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "UPDATE interests "
				  "SET status = 'R' "
				  "WHERE user_id = ? "
				  "	AND unit_id = ? "
				  "	AND EXISTS ( "
				  "		SELECT 1 "
				  "		FROM units "
				  "		WHERE id = interests.unit_id AND status = 'A')");
	sqlite3_bind_int(stmt, 1, user_id);
	sqlite3_bind_int(stmt, 2, unit_id);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc == SQLITE_CONSTRAINT)
		return DBERROR_ALREADY_EXISTS;
	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	if (sqlite3_changes(s_db) == 0)
		return DBERROR_NO_SUCH_ENTRY;
	return DBERROR_NONE;
}

db_error_t db_unreserve_unit(int unit_id, int user_id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, false)) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "UPDATE interests SET status = 'I' WHERE user_id = ? AND unit_id = ? AND status = 'R'");
	sqlite3_bind_int(stmt, 1, user_id);
	sqlite3_bind_int(stmt, 2, unit_id);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	if (sqlite3_changes(s_db) == 0)
		return DBERROR_NO_SUCH_ENTRY;
	return DBERROR_NONE;
}

db_error_t db_sell_unit(int unit_id, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, false)) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_exec(s_db, "BEGIN IMMEDIATE", NULL, NULL, NULL);

	sqlite3_stmt* stmt;

	DB_STMT(stmt, "UPDATE units SET status = 'S' WHERE id = ?");
	sqlite3_bind_int(stmt, 1, unit_id);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE) {
		sqlite3_exec(s_db, "ROLLBACK", NULL, NULL, NULL);
		return DBERROR_ANY;
	}

	if (sqlite3_changes(s_db) == 0) {
		sqlite3_exec(s_db, "ROLLBACK", NULL, NULL, NULL);
		return DBERROR_NO_SUCH_ENTRY;
	}

	DB_STMT(stmt, "DELETE FROM interests WHERE unit_id = ?");
	sqlite3_bind_int(stmt, 1, unit_id);

	rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE) {
		sqlite3_exec(s_db, "ROLLBACK", NULL, NULL, NULL);
		return DBERROR_ANY;
	}

	sqlite3_exec(s_db, "COMMIT", NULL, NULL, NULL);

	return DBERROR_NONE;
}

db_error_t db_logout_user(token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "DELETE FROM user_sessions WHERE token = ?");
	sqlite3_bind_text(stmt, 1, token, -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	if (sqlite3_changes(s_db) == 0)
		return DBERROR_NO_SUCH_ENTRY;
	return DBERROR_NONE;
}

db_error_t db_logout_employee(token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "DELETE FROM employee_sessions WHERE token = ?");
	sqlite3_bind_text(stmt, 1, token, -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);
	sqlite3_finalize(stmt);

	if (rc != SQLITE_DONE)
		return DBERROR_ANY;
	if (sqlite3_changes(s_db) == 0)
		return DBERROR_NO_SUCH_ENTRY;
	return DBERROR_NONE;
}

db_error_t db_get_user_name(token_t token, char** nameOUT) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	int id = -1;
	if ((id = db_verify_user_token(token)) == -1) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "SELECT COALESCE(NULLIF(name, ''), email) FROM users WHERE id = ?");
	sqlite3_bind_int(stmt, 1, id);

	int rc = sqlite3_step(stmt);
	db_error_t err = DBERROR_ANY;
	if (rc == SQLITE_ROW) {
		*nameOUT = strdup((const char*)sqlite3_column_text(stmt, 0));
		err = DBERROR_NONE;
	}
	sqlite3_finalize(stmt);
	return err;
}

db_error_t db_get_employee_name(token_t token, char** nameOUT) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!db_verify_employee_token(token, false)) {
		return DBERROR_NO_VALID_SESSION;
	}

	sqlite3_stmt* stmt;
	DB_STMT(stmt, "SELECT name FROM employees JOIN employee_sessions ON employees.id = employee_sessions.employee_id WHERE "
				  "employee_sessions.token = ?");
	sqlite3_bind_text(stmt, 1, token, -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);
	db_error_t err = DBERROR_ANY;
	if (rc == SQLITE_ROW) {
		*nameOUT = strdup((const char*)sqlite3_column_text(stmt, 0));
		err = DBERROR_NONE;
	}
	sqlite3_finalize(stmt);
	return err;
}

html_response_t db_list_investments(cstr name, cstr city, bool avaliable, bool interest, db_investment_sort_direction_t sd,
									token_t token) {
	if (!s_db)
		return html_response();
	int id = db_verify_user_token(token);
	bool admin = false;
	bool employee = false;
	if (id == -1) {
		admin = db_verify_employee_token(token, true);
		employee = db_verify_employee_token(token, false);
	}
	sqlite3_stmt* stmt;
	cstr sort_str = nullptr;
	switch (sd) {
	case DB_ISD_NAME_ASC:
		sort_str = "name ASC, city DESC, created_at DESC";
		break;
	case DB_ISD_NAME_DESC:
		sort_str = "name DESC, city DESC, created_at DESC";
		break;
	case DB_ISD_CITY_ASC:
		sort_str = "city ASC, name DESC, created_at DESC";
		break;
	case DB_ISD_CITY_DESC:
		sort_str = "city DESC, name DESC, created_at DESC";
		break;
	case DB_ISD_DATE_NEW:
		sort_str = "created_at DESC, name DESC, city DESC";
		break;
	case DB_ISD_DATE_OLD:
		sort_str = "created_at ASC, name DESC, city DESC";
		break;
	default:
		sort_str = "name ASC, city DESC, created_at DESC";
		break;
	}
	char query[2048] = {0};
	snprintf(query, sizeof(query),
			 "SELECT name, city, description, created_at FROM investments "
			 "WHERE (? = '' OR name LIKE '%%' || ? || '%%') AND "
			 "(? IS '' OR city LIKE '%%' || ? || '%%') AND "
			 "(NOT ? OR EXISTS ( "
			 "	SELECT 1 FROM units "
			 "	WHERE investment_id = investments.id AND status = 'A' "
			 ")) AND "
			 "(NOT ? OR EXISTS ( "
			 "	SELECT 1 FROM interests JOIN units ON units.id = interests.unit_id "
			 "	WHERE units.investment_id = investments.id "
			 ")) ORDER BY %s",
			 sort_str);
	if (sqlite3_prepare_v2(s_db, query, -1, &stmt, ((void*)0)) != 0) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return html_response();
	}
	if (!name)
		name = "";
	sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, name, -1, SQLITE_TRANSIENT);
	if (!city)
		city = "";
	sqlite3_bind_text(stmt, 3, city, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 4, city, -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt, 5, avaliable);
	sqlite3_bind_int(stmt, 6, (interest && id != -1) ? 1 : 0);

	html_response_t hr = html_response();

	html_response_printf(&hr, "<table>\r\n");
	html_response_printf(&hr, "<tr>\r\n");
	html_response_printf(&hr, "<th>Name</th>\r\n");
	html_response_printf(&hr, "<th>City</th>\r\n");
	html_response_printf(&hr, "<th>Description</th>\r\n");
	html_response_printf(&hr, "<th>Created at</th>\r\n");
	if (admin)
		html_response_printf(&hr, "<th>Action</th>\r\n");
	html_response_printf(&hr, "</tr>\r\n");
	while (sqlite3_step(stmt) == SQLITE_ROW) {
		cstr name = (cstr)sqlite3_column_text(stmt, 0);
		cstr city = (cstr)sqlite3_column_text(stmt, 1);
		cstr desc = (cstr)sqlite3_column_text(stmt, 2);
		cstr date = (cstr)sqlite3_column_text(stmt, 3);
		if (employee)
			html_response_printf(&hr, "<tr onclick=\"window.location='/admin/units.html?search-name=%s'\">", name);
		else
			html_response_printf(&hr, "<tr onclick=\"window.location='/units.html?search-name=%s'\">", name);
		html_response_printf(&hr, "<td>%s</td>\r\n", (name) ? name : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", (city) ? city : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", (desc) ? desc : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", (date) ? date : "(NULL)");
		if (admin)
			html_response_printf(&hr,
								 "<td class='centered_col'><button type='button' "
								 "hx-post='/epa_rm_investment' "
								 "hx-vals='{\"name\": \"%s\"}' "
								 "hx-trigger='click consume' "
								 "hx-swap='none' "
								 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
								 "Remove</button></td>\r\n",
								 name);
		html_response_printf(&hr, "</tr>\r\n");
	}
	html_response_printf(&hr, "</table>");
	sqlite3_finalize(stmt);
	return hr;
}

html_response_t db_list_investments_options() {
	sqlite3_stmt* stmt;
	if (sqlite3_prepare_v2(s_db, "SELECT name FROM investments", -1, &stmt, ((void*)0)) != 0) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return html_response();
	}

	html_response_t hr = html_response();
	while (sqlite3_step(stmt) == SQLITE_ROW) {
		cstr name = (cstr)sqlite3_column_text(stmt, 0);
		if (!name)
			name = "(NULL)";
		html_response_printf(&hr, "<option value='%s'>%s</option>", name, name);
	}
	return hr;
}

html_response_t db_list_units(cstr invest_name, db_unit_status_t status, bool interest, db_unit_type_flag_t type,
							  db_unit_sort_direction_t sd, token_t token) {
	if (!s_db)
		return html_response();
	int id = db_verify_user_token(token);
	bool admin = false;
	if (id == -1) {
		admin = db_verify_employee_token(token, true);
	}
	sqlite3_stmt* stmt;
	cstr sort_str = nullptr;
	sort_str = "name ASC";
	switch (sd) {
	case DB_USD_NAME_ASC:
		sort_str = "name ASC";
		break;
	case DB_USD_NAME_DESC:
		sort_str = "name DESC";
		break;
	case DB_USD_PRICE_ASC:
		sort_str = "price ASC";
		break;
	case DB_USD_PRICE_DESC:
		sort_str = "price DESC";
		break;
	default:
		sort_str = "name DESC";
	}
	char query[2048] = {0};
	snprintf(query, sizeof(query),
			 "SELECT name, typ, num, price, status, "
			 "CASE WHEN EXISTS ( "
			 "   SELECT 1 FROM interests "
			 "   WHERE units.id = interests.unit_id AND interests.user_id = ? "
			 ") THEN 1 ELSE 0 END AS is_interested, units.id "
			 "FROM units "
			 "JOIN investments ON units.investment_id = investments.id "
			 "WHERE (? = '' OR investments.name LIKE '%%' || ? || '%%') AND "
			 "(typ = ? OR typ = ? OR typ = ?) AND "
			 "(? OR status = ?) AND (NOT ? OR is_interested = 1)"
			 "ORDER BY %s",
			 sort_str);
	if (sqlite3_prepare_v2(s_db, query, -1, &stmt, ((void*)0)) != 0) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return html_response();
	}
	if (!invest_name)
		invest_name = "";
	sqlite3_bind_int(stmt, 1, id);
	sqlite3_bind_text(stmt, 2, invest_name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 3, invest_name, -1, SQLITE_TRANSIENT);
	if (type & DB_UTF_FLAT)
		sqlite3_bind_text(stmt, 4, "F", -1, SQLITE_STATIC);
	else
		sqlite3_bind_text(stmt, 4, "", -1, SQLITE_STATIC);
	if (type & DB_UTF_PARKING)
		sqlite3_bind_text(stmt, 5, "P", -1, SQLITE_STATIC);
	else
		sqlite3_bind_text(stmt, 5, "", -1, SQLITE_STATIC);
	if (type & DB_UTF_STORAGE)
		sqlite3_bind_text(stmt, 6, "S", -1, SQLITE_STATIC);
	else
		sqlite3_bind_text(stmt, 6, "", -1, SQLITE_STATIC);
	if (status == DB_US_ALL) {
		sqlite3_bind_int(stmt, 7, 1);
		sqlite3_bind_text(stmt, 8, "", -1, SQLITE_STATIC);
	} else if (status == DB_US_AVAILABLE) {
		sqlite3_bind_int(stmt, 7, 0);
		sqlite3_bind_text(stmt, 8, "A", -1, SQLITE_STATIC);
	} else if (status == DB_US_SOLD) {
		sqlite3_bind_int(stmt, 7, 0);
		sqlite3_bind_text(stmt, 8, "S", -1, SQLITE_STATIC);
	}
	sqlite3_bind_int(stmt, 9, interest);

	html_response_t hr = html_response();

	html_response_printf(&hr, "<table>\r\n");
	html_response_printf(&hr, "<tr>\r\n");
	html_response_printf(&hr, "<th>Investment</th>\r\n");
	html_response_printf(&hr, "<th>Type</th>\r\n");
	html_response_printf(&hr, "<th>Number</th>\r\n");
	html_response_printf(&hr, "<th>Price</th>\r\n");
	html_response_printf(&hr, "<th>Status</th>\r\n");
	if (id != -1)
		html_response_printf(&hr, "<th>Interests</th>\r\n");
	else if (admin)
		html_response_printf(&hr, "<th>Action</th>\r\n");
	html_response_printf(&hr, "</tr>\r\n");
	while (sqlite3_step(stmt) == SQLITE_ROW) {
		cstr name = (cstr)sqlite3_column_text(stmt, 0);
		cstr type = (cstr)sqlite3_column_text(stmt, 1);
		int num = sqlite3_column_int(stmt, 2);
		int price = sqlite3_column_int(stmt, 3);
		cstr stat = (cstr)sqlite3_column_text(stmt, 4);
		int is_interested = sqlite3_column_int(stmt, 5);
		int unit_id = sqlite3_column_int(stmt, 6);
		cstr type_str = "";
		cstr stat_str = "";
		if (strncmp(type, "F", 1) == 0)
			type_str = "Flat";
		else if (strncmp(type, "S", 1) == 0)
			type_str = "Storage unit";
		else if (strncmp(type, "P", 1) == 0)
			type_str = "Parking lot";
		if (strncmp(stat, "A", 1) == 0)
			stat_str = "Available";
		else if (strncmp(stat, "S", 1) == 0)
			stat_str = "Sold";
		html_response_printf(&hr, "<tr>\r\n");
		html_response_printf(&hr, "<td>%s</td>\r\n", (name) ? name : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", type_str);
		html_response_printf(&hr, "<td>%d</td>\r\n", num);
		html_response_printf(&hr, "<td>%d</td>\r\n", price);
		html_response_printf(&hr, "<td>%s</td>\r\n", stat_str);
		if (id != -1) {
			if (!is_interested)
				html_response_printf(&hr,
									 "<td class='centered_col'><button type='button' "
									 "hx-post='/ep_add_interest' "
									 "hx-vals='{\"unit_id\": %d}' "
									 "hx-swap='none' "
									 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
									 "Add interest</button></td>\r\n",
									 unit_id);
			else
				html_response_printf(&hr,
									 "<td class='centered_col'><button type='button' "
									 "hx-post='/ep_rm_interest' "
									 "hx-vals='{\"unit_id\": %d}' "
									 "hx-swap='none' "
									 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
									 "Remove interest</button></td>\r\n",
									 unit_id);
		} else if (admin)
			html_response_printf(&hr,
								 "<td class='centered_col'><button type='button' "
								 "hx-post='/epa_rm_unit' "
								 "hx-vals='{\"unit_id\": %d}' "
								 "hx-swap='none' "
								 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
								 "Remove</button></td>\r\n",
								 unit_id);

		html_response_printf(&hr, "</tr>\r\n");
	}
	html_response_printf(&hr, "</table>");
	sqlite3_finalize(stmt);
	return hr;
}

html_response_t db_list_interests(cstr invest_name, db_interest_status_t status, db_unit_type_flag_t type,
								  db_unit_sort_direction_t sd, token_t token) {
	if (!s_db)
		return html_response();
	int id = db_verify_user_token(token);
	sqlite3_stmt* stmt;
	cstr sort_str = nullptr;
	sort_str = "name ASC";
	switch (sd) {
	case DB_USD_NAME_ASC:
		sort_str = "name ASC";
		break;
	case DB_USD_NAME_DESC:
		sort_str = "name DESC";
		break;
	case DB_USD_PRICE_ASC:
		sort_str = "price ASC";
		break;
	case DB_USD_PRICE_DESC:
		sort_str = "price DESC";
		break;
	default:
		sort_str = "name DESC";
	}
	char query[2048] = {0};
	snprintf(query, sizeof(query),
			 "SELECT investments.name, units.typ, units.num, units.price, interests.status, units.id "
			 "FROM interests "
			 "JOIN units ON units.id = interests.unit_id "
			 "JOIN investments ON units.investment_id = investments.id "
			 "WHERE interests.user_id = ? AND (? = '' OR investments.name LIKE '%%' || ? || '%%') AND "
			 "(units.typ = ? OR units.typ = ? OR units.typ = ?) AND "
			 "(? OR interests.status = ?) "
			 "ORDER BY %s",
			 sort_str);
	if (sqlite3_prepare_v2(s_db, query, -1, &stmt, ((void*)0)) != 0) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return html_response();
	}
	if (!invest_name)
		invest_name = "";
	sqlite3_bind_int(stmt, 1, id);
	sqlite3_bind_text(stmt, 2, invest_name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 3, invest_name, -1, SQLITE_TRANSIENT);
	if (type & DB_UTF_FLAT)
		sqlite3_bind_text(stmt, 4, "F", -1, SQLITE_STATIC);
	else
		sqlite3_bind_text(stmt, 4, "", -1, SQLITE_STATIC);
	if (type & DB_UTF_PARKING)
		sqlite3_bind_text(stmt, 5, "P", -1, SQLITE_STATIC);
	else
		sqlite3_bind_text(stmt, 5, "", -1, SQLITE_STATIC);
	if (type & DB_UTF_STORAGE)
		sqlite3_bind_text(stmt, 6, "S", -1, SQLITE_STATIC);
	else
		sqlite3_bind_text(stmt, 6, "", -1, SQLITE_STATIC);
	if (status == DB_IS_ALL) {
		sqlite3_bind_int(stmt, 7, 1);
		sqlite3_bind_text(stmt, 8, "", -1, SQLITE_STATIC);
	} else if (status == DB_IS_INTEREST) {
		sqlite3_bind_int(stmt, 7, 0);
		sqlite3_bind_text(stmt, 8, "I", -1, SQLITE_STATIC);
	} else if (status == DB_IS_RESERVATION) {
		sqlite3_bind_int(stmt, 7, 0);
		sqlite3_bind_text(stmt, 8, "R", -1, SQLITE_STATIC);
	}

	html_response_t hr = html_response();

	html_response_printf(&hr, "<table>\r\n");
	html_response_printf(&hr, "<tr>\r\n");
	html_response_printf(&hr, "<th>Investment</th>\r\n");
	html_response_printf(&hr, "<th>Type</th>\r\n");
	html_response_printf(&hr, "<th>Number</th>\r\n");
	html_response_printf(&hr, "<th>Price</th>\r\n");
	html_response_printf(&hr, "<th>Status</th>\r\n");
	if (id != -1)
		html_response_printf(&hr, "<th>Interests</th>\r\n");
	html_response_printf(&hr, "</tr>\r\n");
	while (sqlite3_step(stmt) == SQLITE_ROW) {
		cstr name = (cstr)sqlite3_column_text(stmt, 0);
		cstr type = (cstr)sqlite3_column_text(stmt, 1);
		int num = sqlite3_column_int(stmt, 2);
		int price = sqlite3_column_int(stmt, 3);
		cstr stat = (cstr)sqlite3_column_text(stmt, 4);
		int unit_id = sqlite3_column_int(stmt, 5);
		cstr type_str = "";
		cstr stat_str = "";
		if (strncmp(type, "F", 1) == 0)
			type_str = "Flat";
		else if (strncmp(type, "S", 1) == 0)
			type_str = "Storage unit";
		else if (strncmp(type, "P", 1) == 0)
			type_str = "Parking lot";
		if (strncmp(stat, "I", 1) == 0)
			stat_str = "Interest";
		else if (strncmp(stat, "R", 1) == 0)
			stat_str = "Reservation";
		html_response_printf(&hr, "<tr>\r\n");
		html_response_printf(&hr, "<td>%s</td>\r\n", (name) ? name : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", type_str);
		html_response_printf(&hr, "<td>%d</td>\r\n", num);
		html_response_printf(&hr, "<td>%d</td>\r\n", price);
		html_response_printf(&hr, "<td>%s</td>\r\n", stat_str);
		if (id != -1)
			html_response_printf(&hr,
								 "<td class='centered_col'><button type='button' "
								 "hx-post='/ep_rm_interest' "
								 "hx-vals='{\"unit_id\": %d}' "
								 "hx-swap='none' "
								 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
								 "Remove</button></td>\r\n",
								 unit_id);
		html_response_printf(&hr, "</tr>\r\n");
	}
	html_response_printf(&hr, "</table>");
	sqlite3_finalize(stmt);
	return hr;
}

html_response_t db_list_interests_fe(cstr invest_name, cstr user, db_interest_status_t status, db_unit_type_flag_t type,
									 db_unit_sort_direction_t sd, token_t token) {
	if (!s_db)
		return html_response();
	int id = db_verify_user_token(token);
	bool employee = false;
	if (id == -1) {
		employee = db_verify_employee_token(token, false);
	}
	sqlite3_stmt* stmt;
	cstr sort_str = nullptr;
	sort_str = "investments.name ASC";
	switch (sd) {
	case DB_USD_NAME_ASC:
		sort_str = "investments.name ASC";
		break;
	case DB_USD_NAME_DESC:
		sort_str = "investments.name DESC";
		break;
	case DB_USD_PRICE_ASC:
		sort_str = "price ASC";
		break;
	case DB_USD_PRICE_DESC:
		sort_str = "price DESC";
		break;
	default:
		sort_str = "investments.name DESC";
	}
	char query[2048] = {0};
	snprintf(query, sizeof(query),
			 "SELECT investments.name, users.email, units.typ, units.num, units.price, interests.status, units.id, users.id "
			 "FROM interests "
			 "JOIN units ON units.id = interests.unit_id "
			 "JOIN investments ON units.investment_id = investments.id "
			 "JOIN users ON users.id = interests.user_id "
			 "WHERE (? = '' OR users.email LIKE '%%' || ? || '%%') AND "
			 "(? = '' OR investments.name LIKE '%%' || ? || '%%') AND "
			 "(units.typ = ? OR units.typ = ? OR units.typ = ?) AND "
			 "(? OR interests.status = ?) "
			 "ORDER BY %s",
			 sort_str);
	if (sqlite3_prepare_v2(s_db, query, -1, &stmt, ((void*)0)) != 0) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return html_response();
	}
	if (!invest_name)
		invest_name = "";
	if (!user)
		user = "";
	sqlite3_bind_text(stmt, 1, user, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, user, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 3, invest_name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 4, invest_name, -1, SQLITE_TRANSIENT);
	if (type & DB_UTF_FLAT)
		sqlite3_bind_text(stmt, 5, "F", -1, SQLITE_STATIC);
	else
		sqlite3_bind_text(stmt, 5, "", -1, SQLITE_STATIC);
	if (type & DB_UTF_PARKING)
		sqlite3_bind_text(stmt, 6, "P", -1, SQLITE_STATIC);
	else
		sqlite3_bind_text(stmt, 6, "", -1, SQLITE_STATIC);
	if (type & DB_UTF_STORAGE)
		sqlite3_bind_text(stmt, 7, "S", -1, SQLITE_STATIC);
	else
		sqlite3_bind_text(stmt, 7, "", -1, SQLITE_STATIC);
	if (status == DB_IS_ALL) {
		sqlite3_bind_int(stmt, 8, 1);
		sqlite3_bind_text(stmt, 9, "", -1, SQLITE_STATIC);
	} else if (status == DB_IS_INTEREST) {
		sqlite3_bind_int(stmt, 8, 0);
		sqlite3_bind_text(stmt, 9, "I", -1, SQLITE_STATIC);
	} else if (status == DB_IS_RESERVATION) {
		sqlite3_bind_int(stmt, 8, 0);
		sqlite3_bind_text(stmt, 9, "R", -1, SQLITE_STATIC);
	}

	html_response_t hr = html_response();

	html_response_printf(&hr, "<table>\r\n");
	html_response_printf(&hr, "<tr>\r\n");
	html_response_printf(&hr, "<th>Investment</th>\r\n");
	html_response_printf(&hr, "<th>Email</th>\r\n");
	html_response_printf(&hr, "<th>Type</th>\r\n");
	html_response_printf(&hr, "<th>Number</th>\r\n");
	html_response_printf(&hr, "<th>Price</th>\r\n");
	html_response_printf(&hr, "<th>Status</th>\r\n");
	if (employee)
		html_response_printf(&hr, "<th>Actions</th>\r\n");
	html_response_printf(&hr, "</tr>\r\n");
	while (sqlite3_step(stmt) == SQLITE_ROW) {
		cstr name = (cstr)sqlite3_column_text(stmt, 0);
		cstr email = (cstr)sqlite3_column_text(stmt, 1);
		cstr type = (cstr)sqlite3_column_text(stmt, 2);
		int num = sqlite3_column_int(stmt, 3);
		int price = sqlite3_column_int(stmt, 4);
		cstr stat = (cstr)sqlite3_column_text(stmt, 5);
		int unit_id = sqlite3_column_int(stmt, 6);
		int user_id = sqlite3_column_int(stmt, 7);
		cstr type_str = "";
		cstr stat_str = "";
		if (strncmp(type, "F", 1) == 0)
			type_str = "Flat";
		else if (strncmp(type, "S", 1) == 0)
			type_str = "Storage unit";
		else if (strncmp(type, "P", 1) == 0)
			type_str = "Parking lot";
		if (strncmp(stat, "I", 1) == 0)
			stat_str = "Interest";
		else if (strncmp(stat, "R", 1) == 0)
			stat_str = "Reservation";
		html_response_printf(&hr, "<tr>\r\n");
		html_response_printf(&hr, "<td>%s</td>\r\n", (name) ? name : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", (email) ? email : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", type_str);
		html_response_printf(&hr, "<td>%d</td>\r\n", num);
		html_response_printf(&hr, "<td>%d</td>\r\n", price);
		html_response_printf(&hr, "<td>%s</td>\r\n", stat_str);
		if (employee) {
			if (strncmp(stat, "I", 1) == 0) {
				html_response_printf(&hr,
									 "<td class='centered_col'><button type='button' "
									 "hx-post='/epa_reserve' "
									 "hx-vals='{\"user_id\": %d, \"unit_id\": %d}' "
									 "hx-swap='none' "
									 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
									 "Reserve</button></td>\r\n",
									 user_id, unit_id);

			} else if (strncmp(stat, "R", 1) == 0) {
				html_response_printf(&hr,
									 "<td class='centered_col'><button type='button' "
									 "hx-post='/epa_unreserve' "
									 "hx-vals='{\"user_id\": %d, \"unit_id\": %d}' "
									 "hx-swap='none' "
									 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
									 "Remove reservation</button>\r\n",
									 user_id, unit_id);
				html_response_printf(&hr,
									 "<button type='button' "
									 "hx-post='/epa_sell' "
									 "hx-vals='{\"unit_id\": %d}' "
									 "hx-swap='none' "
									 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
									 "Sell</button></td>\r\n",
									 unit_id);
			}
		}
		html_response_printf(&hr, "</tr>\r\n");
	}
	html_response_printf(&hr, "</table>");
	sqlite3_finalize(stmt);
	return hr;
}

html_response_t db_list_employee(cstr name, db_employee_status_t status, token_t token) {
	if (!s_db)
		return html_response();
	if (!db_verify_employee_token(token, true))
		return html_response();
	sqlite3_stmt* stmt;
	if (!name)
		name = "";
	if (sqlite3_prepare_v2(s_db,
						   "SELECT id, name, admin FROM employees "
						   "WHERE (? = '' OR name LIKE '%' || ? || '%') "
						   "AND (? OR admin = ?) ",
						   -1, &stmt, ((void*)0)) != 0) {
		fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
		return html_response();
	}
	sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt, 3, status == DB_ES_ALL);
	sqlite3_bind_int(stmt, 4, status);

	html_response_t hr = html_response();

	html_response_printf(&hr, "<table>\r\n");
	html_response_printf(&hr, "<tr>\r\n");
	html_response_printf(&hr, "<th>ID</th>\r\n");
	html_response_printf(&hr, "<th>Name</th>\r\n");
	html_response_printf(&hr, "<th>Role</th>\r\n");
	html_response_printf(&hr, "<th>Actions</th>\r\n");
	html_response_printf(&hr, "</tr>\r\n");
	while (sqlite3_step(stmt) == SQLITE_ROW) {
		int id = sqlite3_column_int(stmt, 0);
		cstr name = (cstr)sqlite3_column_text(stmt, 1);
		int admin = sqlite3_column_int(stmt, 2);
		html_response_printf(&hr, "<tr>\r\n");
		html_response_printf(&hr, "<td>%d</td>\r\n", id);
		html_response_printf(&hr, "<td>%s</td>\r\n", (name) ? name : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", (cstr[2]){"Employee", "Admin"}[admin]);
		html_response_printf(&hr,
							 "<td class='centered_col'><button type='button' "
							 "hx-post='/epa_%s' "
							 "hx-vals='{\"id\": %d}' "
							 "hx-swap='none' "
							 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
							 "%s</button>\r\n",
							 (cstr[2]){"admin", "unadmin"}[admin], id, (cstr[2]){"Make admin", "Remove admin"}[admin]);
		html_response_printf(&hr,
							 "<button type='button' "
							 "hx-post='/epa_rm_employee' "
							 "hx-vals='{\"id\": %d}' "
							 "hx-swap='none' "
							 "hx-on::after-request=\"htmx.trigger(document.body, 'refresh')\">"
							 "Remove</button></td>\r\n",
							 id);
	}
	html_response_printf(&hr, "</tr>\r\n");
	html_response_printf(&hr, "</table>");
	sqlite3_finalize(stmt);
	return hr;
}
