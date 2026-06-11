#ifndef DB_H
#define DB_H

#include "html.h"
#include "types.h"
#include <uuid/uuid.h>

#define TOKEN_SIZE 36
typedef char token_t[TOKEN_SIZE + 1];

typedef enum {
	DBERROR_NONE = 0,
	DBERROR_ANY,
	DBERROR_DB_OPEN,
	DBERROR_DB_CLOSED,
	DBERROR_FAILED_TO_OPEN,
	DBERROR_DB_IS_RO,
	DBERROR_INVALID_EMAIL,
	DBERROR_ALREADY_EXISTS,
	DBERROR_INVALID_NAME,
	DBERROR_DOES_NOT_EXIST,
	DBERROR_NO_VALID_SESSION,
	DBERROR_NO_SUCH_ENTRY,
} db_error_t;

typedef enum { UT_FLAT, UT_STORAGE, UT_PARKING } unit_type_t;

typedef enum { US_AVALIABLE, US_SOLD } unit_status_t;

typedef enum {
	IS_INTREST,
	IS_RESERVED,
} interest_status_t;

cstr dberror_stringify(db_error_t err);

// return -1 on invalid
int db_verify_user_token(token_t token);
bool db_verify_employee_token(token_t token, bool admin);

db_error_t db_open(cstr path);
db_error_t db_close();

db_error_t db_add_user(cstr email, cstr name, cstr password);
db_error_t db_add_employee(bool admin, cstr name, cstr password, token_t token);

db_error_t db_add_investment(cstr name, cstr city, cstr desc, token_t token);
db_error_t db_add_unit(cstr invest_name, unit_type_t type, u32 number, u32 price, token_t token);
db_error_t db_add_interest(int unit_id, token_t token);
db_error_t db_add_reservation(int user_id, int unit_id, token_t token);

db_error_t db_login_user(cstr email, cstr password, token_t* tokenOUT);
db_error_t db_login_employee(int id, cstr password, token_t* tokenOUT);

db_error_t db_employee_make_admin(int id, token_t token);
db_error_t db_employee_unmake_admin(int id, token_t token);

db_error_t db_remove_user(token_t token);
db_error_t db_remove_employee(int id, token_t token);

db_error_t db_remove_investment(cstr name, token_t token);
db_error_t db_remove_unit(int id, token_t token);
db_error_t db_remove_interest(int unit_id, token_t token);

db_error_t db_reserve_unit(int unit_id, int user_id, token_t token);
db_error_t db_unreserve_unit(int unit_id, int user_id, token_t token);
db_error_t db_sell_unit(int unit_id, token_t token);

db_error_t db_logout_user(token_t token);
db_error_t db_logout_employee(token_t token);

db_error_t db_get_user_name(token_t token, char** nameOUT);
db_error_t db_get_employee_name(token_t token, char** nameOUT);

typedef enum {
	DB_ISD_NAME_ASC,
	DB_ISD_NAME_DESC,
	DB_ISD_CITY_ASC,
	DB_ISD_CITY_DESC,
	DB_ISD_DATE_NEW,
	DB_ISD_DATE_OLD,
} db_investment_sort_direction_t;

html_response_t db_list_investments(cstr name, cstr city, bool avaliable, bool interest, db_investment_sort_direction_t sd,
									token_t token);

html_response_t db_list_investments_options();


typedef enum {
	DB_US_AVAILABLE,
	DB_US_SOLD,
	DB_US_ALL,
} db_unit_status_t;

typedef enum : u8 {
	DB_UTF_FLAT = 1ull << 0u,
	DB_UTF_STORAGE = 1ull << 1u,
	DB_UTF_PARKING = 1ull << 2u,
} db_unit_type_flag_t;

typedef enum {
	DB_USD_NAME_ASC,
	DB_USD_NAME_DESC,
	DB_USD_PRICE_ASC,
	DB_USD_PRICE_DESC,
} db_unit_sort_direction_t;

html_response_t db_list_units(cstr invest_name, db_unit_status_t status, bool interest, db_unit_type_flag_t type,
							  db_unit_sort_direction_t sd, token_t token);

typedef enum {
	DB_IS_INTEREST,
	DB_IS_RESERVATION,
	DB_IS_ALL,
} db_interest_status_t;

html_response_t db_list_interests(cstr invest_name, db_interest_status_t status, db_unit_type_flag_t type,
								  db_unit_sort_direction_t sd, token_t token);

html_response_t db_list_interests_fe(cstr invest_name, cstr user, db_interest_status_t status, db_unit_type_flag_t type,
									 db_unit_sort_direction_t sd, token_t token);
typedef enum {
	DB_ES_EMPLOYEE,
	DB_ES_ADMIN,
	DB_ES_ALL,
} db_employee_status_t;

html_response_t db_list_employee(cstr name, db_employee_status_t status, token_t token);

#endif // !DB_H
