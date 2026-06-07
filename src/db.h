#ifndef DB_H
#define DB_H

#include "types.h"
#include <uuid/uuid.h>

typedef char token_t[37];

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

typedef enum {
	UT_FLAT,
	UT_STORAGE,
	UT_PARKING
} unit_type_t;

typedef enum {
	US_AVALIABLE,
	US_SOLD
} unit_status_t;

typedef enum {
	IS_INTREST,
	IS_RESERVED,
} interest_status_t;

cstr dberror_stringify(db_error_t err);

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

db_error_t db_remove_user(token_t token);
db_error_t db_remove_employee(int id, token_t token);

db_error_t db_remove_investment(cstr name, token_t token);
db_error_t db_remove_unit(cstr invest_name, int num, unit_type_t type, token_t token);
db_error_t db_remove_interest(int unit_id, token_t token);

db_error_t db_reserve_unit(int unit_id, int user_id, token_t token);
db_error_t db_unreserve_unit(int unit_id, int user_id, token_t token);
db_error_t db_sell_unit(int unit_id, token_t token);

//TODO: List

#endif // !DB_H
