#include "web.h"
#include "db.h"
#include "html.h"
#include "mongoose.h"
#include <stdio.h>
#include <string.h>

static cstr s_webdir = nullptr;

static void s_get_token(struct mg_http_message* hm, token_t* tokenOUT) {
	struct mg_str key = mg_str("sessionID");
	struct mg_str* cookie = mg_http_get_header(hm, "Cookie");
	if (cookie) {
		struct mg_str val = mg_http_get_header_var(*cookie, key);
		strncpy(*tokenOUT, val.buf, (TOKEN_SIZE > val.len) ? val.len : TOKEN_SIZE);
	}
}

static void s_serve_buttons(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);
	bool admin = db_verify_employee_token(token, true);
	bool employee = db_verify_employee_token(token, false);

	if (admin) {
		mg_http_reply(c, 200, "Content-Type: text/html\r\n",
					  "<a href='/admin/interests.html'><button>Interests</button></a>"
					  "<a href='/admin/employees.html'><button>Employees</button></a>"
					  "<a href='/admin/add_investment.html'><button>Add investment</button></a>"
					  "<a href='/admin/add_unit.html'><button>Add unit</button></a>"
					  "<a href='/admin/add_employee.html'><button>Add employee</button></a>");

	} else if (employee) {
		mg_http_reply(c, 200, "Content-Type: text/html\r\n",
					  "<a href='/admin/interests.html'><button>Interests</button>"
					  "<a href='/admin/add_unit.html'><button>Add unit</button></a>"
					  "<a href='/admin/add_investment.html'><button>Add investment</button></a>");

	} else {
		mg_http_reply(c, 200, "Content-Type: text/html\r\n", "");
	}
}

static void s_serve_navbar(struct mg_connection* c, struct mg_http_message* hm, bool admin) {
	token_t token = {0};
	s_get_token(hm, &token);

	if (!admin) {
		char* name = nullptr;
		db_error_t err = db_get_user_name(token, &name);
		if (err == DBERROR_NONE) {
			mg_http_reply(
				c, 200, "Content-Type: text/html\r\n",
				"<a href='/interests.html' class='btn'>My interests</a> <span>👤 %s</span><a href='/index.html' class='btn' "
				"hx-post='/ep_logout' hx-swap='none'>Logout</a>",
				name);
		} else {
			mg_http_reply(c, 200, "Content-Type: text/html\r\n",
						  "<a href='/login.html' class='btn'>Login</a> <a href='/signup.html' class='btn'>Sign up</a>");
		}
		if (name)
			free(name);
	} else {
		char* name = nullptr;
		db_error_t err = db_get_employee_name(token, &name);
		if (err == DBERROR_NONE) {
			mg_http_reply(c, 200, "Content-Type: text/html\r\n",
						  "<span>👤 %s</span><a href='/admin/index.html' class='btn' "
						  "hx-post='/epa_logout' hx-swap='none'>Logout</a>",
						  name);
		} else {
			mg_http_reply(c, 200, "Content-Type: text/html\r\n", "<a href='/admin/login.html' class='btn'>Login</a>");
		}
		if (name)
			free(name);
	}
}

static void s_serve_login(struct mg_connection* c, struct mg_http_message* hm) {
	char email[64], pass[64];

	mg_http_get_var(&hm->body, "email", email, sizeof(email));
	mg_http_get_var(&hm->body, "password", pass, sizeof(pass));

	token_t token = {0};
	db_error_t err = DBERROR_NONE;
	if ((err = db_login_user(email, pass, &token)) == DBERROR_NONE) {
		char header[256] = {0};
		snprintf(header, sizeof(header),
				 "HX-Redirect: /index.html\r\n"
				 "Set-Cookie: sessionID=%s; HttpOnly; Path=/\r\n",
				 token);
		mg_http_reply(c, 200, header, "");
		return;
	}
	mg_http_reply(c, 200, "Content-Type: text/html\r\n", "<div style='color:red'>Invalid login (%s)</div>",
				  dberror_stringify(err));
}

static void s_serve_admin_login(struct mg_connection* c, struct mg_http_message* hm) {
	char id[64], pass[64];

	mg_http_get_var(&hm->body, "id", id, sizeof(id));
	mg_http_get_var(&hm->body, "password", pass, sizeof(pass));
	int id_num = atoi(id);

	token_t token = {0};
	db_error_t err = DBERROR_NONE;
	if ((err = db_login_employee(id_num, pass, &token)) == DBERROR_NONE) {
		char header[256] = {0};
		snprintf(header, sizeof(header),
				 "HX-Redirect: /admin/index.html\r\n"
				 "Set-Cookie: sessionID=%s; HttpOnly; Path=/\r\n",
				 token);
		mg_http_reply(c, 200, header, "");
		return;
	}
	mg_http_reply(c, 200, "Content-Type: text/html\r\n", "<div style='color:red'>Invalid login (%s)</div>",
				  dberror_stringify(err));
}

static void s_serve_signup(struct mg_connection* c, struct mg_http_message* hm) {
	char user[64], email[64], pass[64];

	mg_http_get_var(&hm->body, "username", user, sizeof(user));
	mg_http_get_var(&hm->body, "email", email, sizeof(email));
	mg_http_get_var(&hm->body, "password", pass, sizeof(pass));

	token_t token = {0};
	db_error_t err = DBERROR_NONE;
	if ((err = db_add_user(email, user, pass)) == DBERROR_NONE) {
		if (db_login_user(email, pass, &token) == DBERROR_NONE) {
			char header[256] = {0};
			snprintf(header, sizeof(header),
					 "HX-Redirect: /index.html\r\n"
					 "Set-Cookie: sessionID=%s; HttpOnly; Path=/\r\n",
					 token);
			mg_http_reply(c, 200, header, "");
			return;
		}
		mg_http_reply(c, 500, "Content-Type: text/html\r\n", "<div style='color:red'>Internal server error</div>");
		return;
	}
	mg_http_reply(c, 200, "Content-Type: text/html\r\n", "<div style='color:red'>Invalid login (%s)</div>",
				  dberror_stringify(err));
}

static void s_serve_logout(struct mg_connection* c, struct mg_http_message* hm, bool admin) {
	token_t token = {0};
	s_get_token(hm, &token);

	if (!admin) {
		(void)db_logout_user(token);
		mg_http_reply(c, 200,
					  "Content-Type: text/html\r\n"
					  "HX-Redirect: /index.html\r\n",
					  "");
	} else {
		(void)db_logout_employee(token);
		mg_http_reply(c, 200,
					  "Content-Type: text/html\r\n"
					  "HX-Redirect: /admin/index.html\r\n",
					  "");
	}
}

static void s_serve_investment_data(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);

	char name[128], city[128], sort[32], status[32], interest[32];
	mg_http_get_var(&hm->query, "search-name", name, sizeof(name));
	mg_http_get_var(&hm->query, "search-city", city, sizeof(city));
	mg_http_get_var(&hm->query, "sort", sort, sizeof(sort));
	mg_http_get_var(&hm->query, "status", status, sizeof(status));
	mg_http_get_var(&hm->query, "interest", interest, sizeof(interest));

	bool is_status = strncmp(status, "available", sizeof(status)) == 0;
	bool is_interest = strncmp(interest, "interest", sizeof(interest)) == 0;
	db_investment_sort_direction_t sd = DB_ISD_NAME_DESC;
	if (strncmp(sort, "name_asc", sizeof(sort)) == 0)
		sd = DB_ISD_NAME_ASC;
	else if (strncmp(sort, "name_desc", sizeof(sort)) == 0)
		sd = DB_ISD_NAME_DESC;
	else if (strncmp(sort, "city_asc", sizeof(sort)) == 0)
		sd = DB_ISD_CITY_ASC;
	else if (strncmp(sort, "city_desc", sizeof(sort)) == 0)
		sd = DB_ISD_CITY_DESC;
	else if (strncmp(sort, "date_new", sizeof(sort)) == 0)
		sd = DB_ISD_DATE_NEW;
	else if (strncmp(sort, "date_old", sizeof(sort)) == 0)
		sd = DB_ISD_DATE_OLD;

	html_response_t hr = db_list_investments(name, city, is_status, is_interest, sd, token);
	if (!html_response_is_valid(&hr)) {
		printf("Server failed at: %s:%d\n", __FILE__, __LINE__);
		mg_http_reply(c, 500, "Content-Type: text/html\r\n", "");
		return;
	}
	mg_http_reply(c, 200, "Content-Type: text/html\r\n", hr.data);
	html_response_destroy(&hr);
}

static void s_serve_units_data(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);

	char name[128], sort[32], status[32], interest[32], flats[32], storgae[32], parking[32];
	mg_http_get_var(&hm->query, "search-name", name, sizeof(name));
	mg_http_get_var(&hm->query, "sort", sort, sizeof(sort));
	mg_http_get_var(&hm->query, "status", status, sizeof(status));
	mg_http_get_var(&hm->query, "interest", interest, sizeof(interest));
	mg_http_get_var(&hm->query, "flats", flats, sizeof(flats));
	mg_http_get_var(&hm->query, "storage", storgae, sizeof(storgae));
	mg_http_get_var(&hm->query, "parking", parking, sizeof(parking));

	db_unit_status_t unit_status = DB_US_ALL;
	if (strncmp(status, "available", sizeof(status)) == 0)
		unit_status = DB_US_AVAILABLE;
	else if (strncmp(status, "sold", sizeof(status)) == 0)
		unit_status = DB_US_SOLD;
	else if (strncmp(status, "all", sizeof(status)) == 0)
		unit_status = DB_US_ALL;
	bool is_interest = strncmp(interest, "true", sizeof(interest)) == 0;
	db_unit_type_flag_t type_flags = 0;
	if (strncmp(flats, "true", sizeof(flats)) == 0)
		type_flags |= DB_UTF_FLAT;
	if (strncmp(storgae, "true", sizeof(storgae)) == 0)
		type_flags |= DB_UTF_STORAGE;
	if (strncmp(parking, "true", sizeof(parking)) == 0)
		type_flags |= DB_UTF_PARKING;

	db_unit_sort_direction_t sd = DB_USD_NAME_DESC;
	if (strncmp(sort, "name_asc", sizeof(sort)) == 0)
		sd = DB_USD_NAME_ASC;
	else if (strncmp(sort, "name_desc", sizeof(sort)) == 0)
		sd = DB_USD_NAME_DESC;
	else if (strncmp(sort, "price_asc", sizeof(sort)) == 0)
		sd = DB_USD_PRICE_ASC;
	else if (strncmp(sort, "price_desc", sizeof(sort)) == 0)
		sd = DB_USD_PRICE_DESC;

	html_response_t hr = db_list_units(name, unit_status, is_interest, type_flags, sd, token);
	if (!html_response_is_valid(&hr)) {
		printf("Server failed at: %s:%d\n", __FILE__, __LINE__);
		mg_http_reply(c, 500, "Content-Type: text/html\r\n", "");
		return;
	}
	mg_http_reply(c, 200, "Content-Type: text/html\r\n", hr.data);
	html_response_destroy(&hr);
}

static void s_serve_interests_data(struct mg_connection* c, struct mg_http_message* hm, bool employee) {
	token_t token = {0};
	s_get_token(hm, &token);

	char name[128], user[128], sort[32], status[32], flats[32], storgae[32], parking[32];
	mg_http_get_var(&hm->query, "search-name", name, sizeof(name));
	if (employee)
		mg_http_get_var(&hm->query, "search-user", user, sizeof(user));
	mg_http_get_var(&hm->query, "sort", sort, sizeof(sort));
	mg_http_get_var(&hm->query, "status", status, sizeof(status));
	mg_http_get_var(&hm->query, "flats", flats, sizeof(flats));
	mg_http_get_var(&hm->query, "storage", storgae, sizeof(storgae));
	mg_http_get_var(&hm->query, "parking", parking, sizeof(parking));

	db_interest_status_t interest_status = DB_IS_ALL;
	if (strncmp(status, "interest", sizeof(status)) == 0)
		interest_status = DB_IS_INTEREST;
	else if (strncmp(status, "reservation", sizeof(status)) == 0)
		interest_status = DB_IS_RESERVATION;
	else if (strncmp(status, "all", sizeof(status)) == 0)
		interest_status = DB_IS_ALL;
	db_unit_type_flag_t type_flags = 0;
	if (strncmp(flats, "true", sizeof(flats)) == 0)
		type_flags |= DB_UTF_FLAT;
	if (strncmp(storgae, "true", sizeof(storgae)) == 0)
		type_flags |= DB_UTF_STORAGE;
	if (strncmp(parking, "true", sizeof(parking)) == 0)
		type_flags |= DB_UTF_PARKING;

	db_unit_sort_direction_t sd = DB_USD_NAME_DESC;
	if (strncmp(sort, "name_asc", sizeof(sort)) == 0)
		sd = DB_USD_NAME_ASC;
	else if (strncmp(sort, "name_desc", sizeof(sort)) == 0)
		sd = DB_USD_NAME_DESC;
	else if (strncmp(sort, "price_asc", sizeof(sort)) == 0)
		sd = DB_USD_PRICE_ASC;
	else if (strncmp(sort, "price_desc", sizeof(sort)) == 0)
		sd = DB_USD_PRICE_DESC;

	html_response_t hr = {0};
	if (employee)
		hr = db_list_interests_fe(name, user, interest_status, type_flags, sd, token);
	else
		hr = db_list_interests(name, interest_status, type_flags, sd, token);
	if (!html_response_is_valid(&hr)) {
		printf("Server failed at: %s:%d\n", __FILE__, __LINE__);
		mg_http_reply(c, 500, "Content-Type: text/html\r\n", "");
		return;
	}
	mg_http_reply(c, 200, "Content-Type: text/html\r\n", hr.data);
	html_response_destroy(&hr);
}
static void s_serve_employees_data(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);

	char name[128], status[32];
	mg_http_get_var(&hm->query, "search-name", name, sizeof(name));
	mg_http_get_var(&hm->query, "status", status, sizeof(status));

	db_employee_status_t employee_status = DB_ES_ALL;
	if (strncmp(status, "employee", sizeof(status)) == 0)
		employee_status = DB_ES_EMPLOYEE;
	else if (strncmp(status, "admin", sizeof(status)) == 0)
		employee_status = DB_ES_ADMIN;
	else if (strncmp(status, "all", sizeof(status)) == 0)
		employee_status = DB_ES_ALL;

	html_response_t hr = db_list_employee(name, employee_status, token);
	if (!html_response_is_valid(&hr)) {
		printf("Server failed at: %s:%d\n", __FILE__, __LINE__);
		mg_http_reply(c, 500, "Content-Type: text/html\r\n", "");
		return;
	}
	mg_http_reply(c, 200, "Content-Type: text/html\r\n", hr.data);
	html_response_destroy(&hr);
}

static void s_serve_add_interst(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);
	char unit_id_str[32];
	mg_http_get_var(&hm->body, "unit_id", unit_id_str, sizeof(unit_id_str));
	int unit_id = atoi(unit_id_str);
	db_error_t err = db_add_interest(unit_id, token);
	switch (err) {
	case DBERROR_NONE:
		mg_http_reply(c, 200, "", "OK\r\n");
		return;
	case DBERROR_ALREADY_EXISTS:
		mg_http_reply(c, 208, "", "Already exists\r\n");
		return;
	case DBERROR_NO_VALID_SESSION:
		mg_http_reply(c, 401, "", "No valid user session\r\n");
		return;
	default:
		mg_http_reply(c, 500, "", "Internal server error\r\n");
		return;
	}
}

static void s_serve_rm_interst(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);
	char unit_id_str[32];
	mg_http_get_var(&hm->body, "unit_id", unit_id_str, sizeof(unit_id_str));
	int unit_id = atoi(unit_id_str);
	db_error_t err = db_remove_interest(unit_id, token);
	switch (err) {
	case DBERROR_NONE:
		mg_http_reply(c, 200, "", "OK\r\n");
		return;
	case DBERROR_NO_SUCH_ENTRY:
		mg_http_reply(c, 400, "", "No such entry\r\n");
		return;
	case DBERROR_NO_VALID_SESSION:
		mg_http_reply(c, 401, "", "No valid user session\r\n");
		return;
	default:
		mg_http_reply(c, 500, "", "Internal server error\r\n");
		return;
	}
}

static void s_serve_rm_investment(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);
	char name[128];
	mg_http_get_var(&hm->body, "name", name, sizeof(name));
	db_error_t err = db_remove_investment(name, token);
	switch (err) {
	case DBERROR_NONE:
		mg_http_reply(c, 200, "", "OK\r\n");
		return;
	case DBERROR_NO_SUCH_ENTRY:
		mg_http_reply(c, 400, "", "No such entry\r\n");
		return;
	case DBERROR_NO_VALID_SESSION:
		mg_http_reply(c, 401, "", "No valid user session\r\n");
		return;
	default:
		mg_http_reply(c, 500, "", "Internal server error\r\n");
		return;
	}
}

static void s_serve_reserve(struct mg_connection* c, struct mg_http_message* hm, bool remove) {
	token_t token = {0};
	s_get_token(hm, &token);
	char user_id_str[32];
	char unit_id_str[32];
	mg_http_get_var(&hm->body, "unit_id", unit_id_str, sizeof(unit_id_str));
	mg_http_get_var(&hm->body, "user_id", user_id_str, sizeof(user_id_str));
	int unit_id = atoi(unit_id_str);
	int user_id = atoi(user_id_str);
	db_error_t err = DBERROR_NONE;
	if (remove)
		err = db_unreserve_unit(unit_id, user_id, token);
	else
		err = db_reserve_unit(unit_id, user_id, token);
	if (err == DBERROR_NONE) {
		mg_http_reply(c, 200, "", "OK\r\n");
		return;
	} else {
		mg_http_reply(c, 500, "", "%s\r\n", dberror_stringify(err));
		return;
	}
}

static void s_serve_sell(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);
	char unit_id_str[32];
	mg_http_get_var(&hm->body, "unit_id", unit_id_str, sizeof(unit_id_str));
	int unit_id = atoi(unit_id_str);
	db_error_t err = db_sell_unit(unit_id, token);
	if (err == DBERROR_NONE) {
		mg_http_reply(c, 200, "", "OK\r\n");
		return;
	} else {
		mg_http_reply(c, 500, "", "%s\r\n", dberror_stringify(err));
		return;
	}
}

static void s_serve_rm_units(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);
	char unit_id_str[32];
	mg_http_get_var(&hm->body, "unit_id", unit_id_str, sizeof(unit_id_str));
	int unit_id = atoi(unit_id_str);
	db_error_t err = db_remove_unit(unit_id, token);
	if (err == DBERROR_NONE) {
		mg_http_reply(c, 200, "", "OK\r\n");
		return;
	} else {
		mg_http_reply(c, 500, "", "%s\r\n", dberror_stringify(err));
		return;
	}
}

static void s_serve_rm_employee(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);
	char id_str[32];
	mg_http_get_var(&hm->body, "id", id_str, sizeof(id_str));
	int id = atoi(id_str);
	db_error_t err = db_remove_employee(id, token);
	if (err == DBERROR_NONE) {
		mg_http_reply(c, 200, "", "OK\r\n");
		return;
	} else {
		mg_http_reply(c, 500, "", "%s\r\n", dberror_stringify(err));
		return;
	}
}

static void s_serve_admin(struct mg_connection* c, struct mg_http_message* hm, bool remove) {
	token_t token = {0};
	s_get_token(hm, &token);
	char id_str[32];
	mg_http_get_var(&hm->body, "id", id_str, sizeof(id_str));
	int id = atoi(id_str);
	db_error_t err = {0};
	if (remove)
		err = db_employee_unmake_admin(id, token);
	else
		err = db_employee_make_admin(id, token);
	if (err == DBERROR_NONE) {
		mg_http_reply(c, 200, "", "OK\r\n");
		return;
	} else {
		mg_http_reply(c, 500, "", "%s\r\n", dberror_stringify(err));
		return;
	}
}

static void s_serve_add_investment(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);

	char name[256];
	char city[256];
	char desc[2048];
	mg_http_get_var(&hm->body, "name", name, sizeof(name));
	mg_http_get_var(&hm->body, "city", city, sizeof(city));
	mg_http_get_var(&hm->body, "desc", desc, sizeof(desc));
	db_error_t err = db_add_investment(name, city, desc, token);
	if (err == DBERROR_NONE) {
		mg_http_reply(c, 200, "HX-Redirect: /admin\r\n", "OK\r\n");
		return;
	} else {
		mg_http_reply(c, 200, "", "<div style'color: red;'>Error (%s)</div>", dberror_stringify(err));
		return;
	}
}

static void s_serve_add_employee(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);

	char name[256];
	char passwd[256];
	mg_http_get_var(&hm->body, "name", name, sizeof(name));
	mg_http_get_var(&hm->body, "passwd", passwd, sizeof(passwd));
	db_error_t err = db_add_employee(false, name, passwd, token);
	if (err == DBERROR_NONE) {
		mg_http_reply(c, 200, "HX-Redirect: /admin\r\n", "OK\r\n");
		return;
	} else {
		mg_http_reply(c, 200, "", "<div style'color: red;'>Error (%s)</div>", dberror_stringify(err));
		return;
	}
}

static void s_serve_investment_options(struct mg_connection* c, struct mg_http_message* hm) {
	(void)hm;
	html_response_t hr = db_list_investments_options();
	if (!html_response_is_valid(&hr)) {
		printf("Server failed at: %s:%d\n", __FILE__, __LINE__);
		mg_http_reply(c, 500, "Content-Type: text/html\r\n", "");
		return;
	}
	mg_http_reply(c, 200, "Content-Type: text/html\r\n", hr.data);
	html_response_destroy(&hr);
}

static void s_serve_add_unit(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);

	char investment_name[256];
	char number_str[32];
	char type_str[32];
	char price_str[32];
	mg_http_get_var(&hm->body, "investment_name", investment_name, sizeof(investment_name));
	mg_http_get_var(&hm->body, "number", number_str, sizeof(number_str));
	mg_http_get_var(&hm->body, "type", type_str, sizeof(type_str));
	mg_http_get_var(&hm->body, "price", price_str, sizeof(price_str));
	int number = atoi(number_str);
	int price = atoi(price_str);
	unit_type_t type = 10;
	if(strcmp(type_str, "flat") == 0) type = UT_FLAT;
	else if(strcmp(type_str, "parking") == 0) type = UT_PARKING;
	else if(strcmp(type_str, "storage") == 0) type = UT_STORAGE;
	db_error_t err = db_add_unit(investment_name, type, number, price, token);
	if (err == DBERROR_NONE) {
		mg_http_reply(c, 200, "HX-Redirect: /admin\r\n", "OK\r\n");
		return;
	} else {
		mg_http_reply(c, 200, "", "<div style'color: red;'>Error (%s)</div>", dberror_stringify(err));
		return;
	}
}

static void s_web_cb(struct mg_connection* c, int ev, void* ev_data) {
	if (ev == MG_EV_HTTP_MSG) {
		struct mg_http_message* hm = (struct mg_http_message*)ev_data;

		if (mg_match(hm->uri, mg_str("/ep_navbar"), nullptr)) {
			s_serve_navbar(c, hm, false);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_navbar"), nullptr)) {
			s_serve_navbar(c, hm, true);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_buttons"), nullptr)) {
			s_serve_buttons(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_login"), nullptr)) {
			s_serve_login(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_login"), nullptr)) {
			s_serve_admin_login(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_signup"), nullptr)) {
			s_serve_signup(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_logout"), nullptr)) {
			s_serve_logout(c, hm, false);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_logout"), nullptr)) {
			s_serve_logout(c, hm, true);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_investment_data"), nullptr)) {
			s_serve_investment_data(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_investment_data"), nullptr)) {
			s_serve_investment_data(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_units_data"), nullptr)) {
			s_serve_units_data(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_units_data"), nullptr)) {
			s_serve_units_data(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_interests_data"), nullptr)) {
			s_serve_interests_data(c, hm, false);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_interests_data"), nullptr)) {
			s_serve_interests_data(c, hm, true);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_employees_data"), nullptr)) {
			s_serve_employees_data(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_reserve"), nullptr)) {
			s_serve_reserve(c, hm, false);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_unreserve"), nullptr)) {
			s_serve_reserve(c, hm, true);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_sell"), nullptr)) {
			s_serve_sell(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_add_interest"), nullptr)) {
			s_serve_add_interst(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_rm_interest"), nullptr)) {
			s_serve_rm_interst(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_rm_investment"), nullptr)) {
			s_serve_rm_investment(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_rm_unit"), nullptr)) {
			s_serve_rm_units(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_rm_employee"), nullptr)) {
			s_serve_rm_employee(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_admin"), nullptr)) {
			s_serve_admin(c, hm, false);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_unadmin"), nullptr)) {
			s_serve_admin(c, hm, true);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_add_investment"), nullptr)) {
			s_serve_add_investment(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_add_employee"), nullptr)) {
			s_serve_add_employee(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_add_unit"), nullptr)) {
			s_serve_add_unit(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/epa_investment_options"), nullptr)) {
			s_serve_investment_options(c, hm);
			return;
		}

		struct mg_http_serve_opts opts = {.root_dir = s_webdir};
		mg_http_serve_dir(c, hm, &opts);
	}
}

// ==================== Public ====================

void web_start_server(u16 port, cstr webdir, struct mg_mgr* mgrOUT) {
	s_webdir = webdir;
	mg_mgr_init(mgrOUT);
	char url[32] = {0};
	snprintf(url, sizeof(url) - 1, "http://0.0.0.0:%hu", port);
	mg_http_listen(mgrOUT, url, s_web_cb, NULL);
}

void web_server_poll(struct mg_mgr* mgr) { mg_mgr_poll(mgr, 100); }

void web_stop_server(struct mg_mgr* mgr) { mg_mgr_free(mgr); }
