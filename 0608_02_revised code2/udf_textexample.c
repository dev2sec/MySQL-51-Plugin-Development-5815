/**
 * textexample and textexample2 UDFs
 * Both these UDFs return a static text of the MySQL version at compile time.
 * textexample uses the pre-allocated 255 character memory provieded by MySQL
 * textexample2 allocates its own memory
 * They should be installed with:
 * CREATE FUNCTION udf_textexample RETURNS STRING SONAME 'udf_textexample.so'
 * CREATE FUNCTION udf_textexample2 RETURNS STRING SONAME 'udf_textexample.so'
 */

#include <stdlib.h>
#include <string.h>
#include <mysql.h>

/**
 * Initialize the UDF
 * Does not need to do much in this UDF
 */
my_bool udf_textexample_init(UDF_INIT *initid, UDF_ARGS *args, char *message)
{
  /* The result is a constant */
  initid->const_item = 1;
  return 0;
}

/**
 * The UDF body
 * Copy MySQL's defined MYSQL_SERVER_VERSION to char *result and set the result
 * length.
 */
char *udf_textexample(UDF_INIT *initid, UDF_ARGS *args, char *result,
                     unsigned long *res_length, char *null_value, char *error)
{
  strcpy(result, MYSQL_SERVER_VERSION);
  *res_length = strlen(MYSQL_SERVER_VERSION);
  return result;
}

/**
 * Initialize the UDF
 * Allocate the memory needed and insert the MYSQL_SERVER_VERSION string into it
 */
my_bool udf_textexample2_init(UDF_INIT *initid, UDF_ARGS *args, char *message)
{
  /* We need to allocate the length of the string in char characters */
  char *textexample = strdup(MYSQL_SERVER_VERSION);

  if (textexample == NULL)
  {
    strcpy(message, "textexample2() allocation error");
    return 1;
  }
  initid->max_length = strlen(MYSQL_SERVER_VERSION);
  initid->ptr = textexample;
  initid->const_item = 1;
  
  return 0;
}

/**
 * Deinitialize the UDF
 * Free the allocated memory for the string
 */
void udf_textexample2_deinit(UDF_INIT *initid)
{
  free(initid->ptr);
}

/**
 * The UDF body
 * Return the string created in statixtext2_init().  Also set the res_length
 */
char *udf_textexample2(UDF_INIT *initid, UDF_ARGS *args, char *result, 
                      unsigned long *res_length, char *null_value, char *error)
{
  *res_length = initid->max_length;
  return initid->ptr;
}

