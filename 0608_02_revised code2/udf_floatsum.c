/**
 * floatsum UDF
 * This aggregate UDF adds up all the floats passed to it and returns a float
 * that has 3 decimal places
 * It should be installed with:
 * CREATE AGGREGATE FUNCTION udf_floatsum RETURNS REAL SONAME 'udf_floatsum.so'
 */

#include <stdlib.h>
#include <string.h>
#include <mysql.h>

/**
 * Initialize the UDF
 * Allocate for the running total double
 * Check that there is only one argument and it is a floating point number
 */
my_bool udf_floatsum_init(UDF_INIT *initid, UDF_ARGS *args, char *message)
{
  double* float_total = malloc(sizeof(double));
  *float_total = 0;
  initid->ptr = (char*) float_total;

  if (args->arg_count != 1)
  {
    strcpy(message, "udf_floatsum() can only accept one argument");
    return 1;
  }

  if (args->arg_type[0] != REAL_RESULT)
  {
    strcpy(message, "udf_floatsum() the argument has to be a floating point number");
    return 1;
  }
  
  /* Set return to 3 decimal places */
  initid->decimals = 3;
  return 0;
}

/**
 * Deinitialize the UDF
 * Free the allocated memory for the double
 */
void udf_floatsum_deinit(UDF_INIT *initid)
{
  free(initid->ptr);
}

/**
 * Next row function
 * Add the first argument to the running total on each row
 */
void udf_floatsum_add(UDF_INIT *initid, UDF_ARGS *args, char *is_null, char *error)
{
  double* float_total;
  float_total = (double*)initid->ptr;
  if (args->args[0])
    *float_total += *(double*)args->args[0];
}

/**
 * Group clear function
 * Resets the total after each group has run and been displayed.
 */

void udf_floatsum_clear(UDF_INIT *initid, char *is_null, char *error)
{
  double* float_total;
  float_total = (double*)initid->ptr;
  *float_total = 0;
}

/**
 * Group return function
 * Returns the running total for each group
 */
double udf_floatsum(UDF_INIT *initid, UDF_ARGS *args, char *is_null, char *error)
{
  double* float_total;
  float_total = (double*)initid->ptr;
  return *float_total;
}
