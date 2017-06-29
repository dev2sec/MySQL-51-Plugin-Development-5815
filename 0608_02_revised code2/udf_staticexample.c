#include <stdlib.h> 
#include <string.h> 
#include <mysql.h>

my_bool udf_staticexample_init(UDF_INIT *initid,
                               UDF_ARGS *args, char *message) 
{
  long long* staticint = malloc(sizeof(long long)); 
  if (staticint == NULL) 
  { 
    strcpy(message, "staticexample() allocation error"); 
    return 1;
  }
  *staticint = 318749; 
  initid->ptr = (char*) staticint;
  initid->maybe_null=0; 
  initid->const_item=1;

  return 0;
}

void udf_staticexample_deinit(UDF_INIT *initid) 
{ 
  free(initid->ptr); 
}

long long udf_staticexample(UDF_INIT *initid,
                UDF_ARGS *args, char *is_null, char *error) 
{ 
  return *(long long*)initid->ptr;
}
