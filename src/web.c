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

static void s_serve_navbar(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);

	char* name = nullptr;
	db_error_t err = db_get_user_name(token, &name);
	if (err == DBERROR_NONE) {
		mg_http_reply(c, 200, "Content-Type: text/html\r\n",
					  "<span>👤 %s</span><a href='/index.html' class='btn' hx-post='/ep_logout' hx-swap='none'>Logout</a>", name);
	} else {
		mg_http_reply(c, 200, "Content-Type: text/html\r\n",
					  "<a href='/login.html' class='btn'>Login</a> <a href='/signup.html' class='btn'>Sign up</a>");
	}
	if (name)
		free(name);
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

static void s_serve_signup(struct mg_connection* c, struct mg_http_message* hm) {
	char user[64], email[64], pass[64];

	mg_http_get_var(&hm->body, "username", user, sizeof(user));
	mg_http_get_var(&hm->body, "email", email, sizeof(email));
	mg_http_get_var(&hm->body, "password", pass, sizeof(pass));

	token_t token = {0};
	db_error_t err = DBERROR_NONE;
	if ((err = db_add_user(email, user, pass)) == DBERROR_NONE) {
		if (db_login_user(user, pass, &token) == DBERROR_NONE) {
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

static void s_serve_logout(struct mg_connection* c, struct mg_http_message* hm) {
	token_t token = {0};
	s_get_token(hm, &token);
	printf("Logout was triggered, token: %s\n", token);

	(void)db_logout_user(token);

	mg_http_reply(c, 200,
				  "Content-Type: text/html\r\n"
				  "HX-Refresh: true\r\n",
				  "<div style='color:red'>Invalid login</div>");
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

	bool is_status = strncmp(status, "available", 9) == 0;
	bool is_interest = strncmp(interest, "interest", 8) == 0;
	db_investments_sort_direction_t sd = DB_ISD_NAME_ASC;
	if (strncmp(sort, "name_asc", 8) == 0)
		sd = DB_ISD_NAME_ASC;
	else if (strncmp(sort, "name_desc", 8) == 0)
		sd = DB_ISD_NAME_DESC;
	else if (strncmp(sort, "city_asc", 8) == 0)
		sd = DB_ISD_CITY_ASC;
	else if (strncmp(sort, "city_desc", 8) == 0)
		sd = DB_ISD_CITY_DESC;
	else if (strncmp(sort, "date_new", 8) == 0)
		sd = DB_ISD_DATE_NEW;
	else if (strncmp(sort, "date_old", 8) == 0)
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

static void s_web_cb(struct mg_connection* c, int ev, void* ev_data) {
	if (ev == MG_EV_HTTP_MSG) {
		struct mg_http_message* hm = (struct mg_http_message*)ev_data;

		if (mg_match(hm->uri, mg_str("/ep_navbar"), nullptr)) {
			s_serve_navbar(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_login"), nullptr)) {
			s_serve_login(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_signup"), nullptr)) {
			s_serve_signup(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_logout"), nullptr)) {
			s_serve_logout(c, hm);
			return;
		}
		if (mg_match(hm->uri, mg_str("/ep_investment_data"), nullptr)) {
			s_serve_investment_data(c, hm);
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
