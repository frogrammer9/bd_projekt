#include "db.h"
#include "html.h"
#include "mongoose.h"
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

// returns users(id), -1 on invalid
static int s_verify_user_token(token_t token) {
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

static bool s_verify_employee_token(token_t token, bool admin) {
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

// ==================== Public ====================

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
	if (!s_verify_employee_token(token, false)) {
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
	if (!s_verify_employee_token(token, false)) {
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
	if ((user_id = s_verify_user_token(token)) == -1) {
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
	if (!s_verify_employee_token(token, false)) {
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
	if (!s_verify_employee_token(token, true)) {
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

db_error_t db_remove_user(token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	int id = -1;
	if ((id = s_verify_user_token(token)) == -1) {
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
	if (!s_verify_employee_token(token, true)) {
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
	if (!s_verify_employee_token(token, true)) {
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

db_error_t db_remove_unit(cstr invest_name, int num, unit_type_t type, token_t token) {
	if (!s_db)
		return DBERROR_DB_CLOSED;
	if (!s_verify_employee_token(token, true)) {
		return DBERROR_NO_VALID_SESSION;
	}
	sqlite3_stmt* stmt;
	DB_STMT(stmt, "SELECT id FROM investments WHERE name = ?");
	sqlite3_bind_text(stmt, 1, invest_name, -1, SQLITE_TRANSIENT);

	int rc = sqlite3_step(stmt);
	if (rc != SQLITE_ROW) {
		sqlite3_finalize(stmt);
		return DBERROR_NO_SUCH_ENTRY;
	}
	int id = sqlite3_column_int(stmt, 0);
	sqlite3_finalize(stmt);

	DB_STMT(stmt, "DELETE FROM units WHERE num = ? AND typ = ? AND investment_id = ?");
	sqlite3_bind_int(stmt, 1, num);
	sqlite3_bind_text(stmt, 2, (cstr[3]){"F", "S", "P"}[type], -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt, 3, id);

	rc = sqlite3_step(stmt);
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
	if ((id = s_verify_user_token(token)) == -1) {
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
	if (!s_verify_employee_token(token, false)) {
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
	if (!s_verify_employee_token(token, false)) {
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
	if (!s_verify_employee_token(token, false)) {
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
	printf("DELETED USER\n");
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
	if ((id = s_verify_user_token(token)) == -1) {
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

html_response_t db_list_investments(cstr name, cstr city, bool avaliable, bool interest, db_investments_sort_direction_t sd,
									token_t token) {
	if (!s_db)
		return html_response();
	int id = s_verify_user_token(token);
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
			 "WHERE (? IS NULL OR ? IS '' OR name LIKE '%%' || ? || '%%') AND "
			 "(? IS NULL OR ? IS '' OR city LIKE '%%' || ? || '%%') AND "
			 "(NOT ? OR EXISTS ( "
			 "	SELECT 1 FROM units "
			 "	WHERE investment_id = investments.id AND status = 'A' "
			 ")) AND "
			 "(NOT ? OR EXISTS ( "
			 "	SELECT 1 FROM interests JOIN units ON units.id = interests.unit_id "
			 "	WHERE units.investment_id = investments.id "
			 ")) ORDER BY %s",
			 sort_str);
	do {
		if (sqlite3_prepare_v2(s_db, query, -1, &stmt, ((void*)0)) != 0) {
			fprintf(stderr, "Failed to create stmt: %s\n", sqlite3_errmsg(s_db));
			return html_response();
		}
	} while (0);
	if (!name)
		name = "";
	sqlite3_bind_text(stmt, 1, name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 2, name, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 3, name, -1, SQLITE_TRANSIENT);
	if (!city)
		city = "";
	sqlite3_bind_text(stmt, 4, city, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 5, city, -1, SQLITE_TRANSIENT);
	sqlite3_bind_text(stmt, 6, city, -1, SQLITE_TRANSIENT);
	sqlite3_bind_int(stmt, 7, avaliable);
	sqlite3_bind_int(stmt, 8, (interest && id != -1) ? 1 : 0);

	html_response_t hr = html_response();

	html_response_printf(&hr, "<table>\r\n");
	html_response_printf(&hr, "<tr>\r\n");
	html_response_printf(&hr, "<th>Name</th>\r\n");
	html_response_printf(&hr, "<th>City</th>\r\n");
	html_response_printf(&hr, "<th>Description</th>\r\n");
	html_response_printf(&hr, "<th>Created at</th>\r\n");
	html_response_printf(&hr, "</tr>\r\n");
	while (sqlite3_step(stmt) == SQLITE_ROW) {
		cstr name = (cstr)sqlite3_column_text(stmt, 0);
		cstr city = (cstr)sqlite3_column_text(stmt, 1);
		cstr desc = (cstr)sqlite3_column_text(stmt, 2);
		cstr date = (cstr)sqlite3_column_text(stmt, 3);
		html_response_printf(&hr, "<tr>\r\n");
		html_response_printf(&hr, "<td>%s</td>\r\n", (name) ? name : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", (city) ? city : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", (desc) ? desc : "(NULL)");
		html_response_printf(&hr, "<td>%s</td>\r\n", (date) ? date : "(NULL)");
		html_response_printf(&hr, "</tr>\r\n");
	}
	html_response_printf(&hr, "</table>");
	sqlite3_finalize(stmt);
	return hr;
}
