#ifndef DB_H
#define DB_H

#include "types.h"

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

db_error_t db_open(cstr path);
db_error_t db_close();

db_error_t db_add_user(cstr email, cstr name, cstr password);
db_error_t db_add_investment(cstr name, cstr city, cstr desc);
db_error_t db_add_unit(cstr invest_name, unit_type_t type, u32 number);
db_error_t db_add_interest(int user_id, int unit_id, interest_status_t status);
db_error_t db_add_employee(bool admin, cstr name, cstr password);

db_error_t db_login_user(cstr email, cstr password, int* idOUT);


#endif // !DB_H
