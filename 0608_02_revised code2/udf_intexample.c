/**
 * intexample UDF
 * This UDF echos any integer passed to it, designed to show error handling
 * It should be installed with:
 * CREATE FUNCTION udf_intexample RETURNS INTEGER SONAME 'udf_integer.so'
 */

#include <string.h>
#include <mysql.h>

/**
 * Initialize the UDF
 * Check that there is only one argument and that argument is an integer
 */
my_bool udf_intexample_init(UDF_INIT *initid, UDF_ARGS *args, char *message)
{
  if (args->arg_count != 1)
  {
    strcpy(message, "udf_intexample() can only accept one argument");
    return 1;
  }

  if (args->arg_type[0] != INT_RESULT)
  {
    strcpy(message, "udf_intexample() the argument has to be an integer");
    return 1;
  }
    
  return 0;
}

/**
 * The UDF body
 * Return the integer passed in the first argument
 */
long long udf_intexample(UDF_INIT *initid, UDF_ARGS *args,
                         char *is_null, char *error)
{
  return *(long long*)args->args[0];
}
