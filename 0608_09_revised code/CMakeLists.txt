INCLUDE("${PROJECT_SOURCE_DIR}/storage/mysql_storage_engine.cmake")
SET(HTML_SOURCES ha_html.cc htmlutils.cc)
MYSQL_STORAGE_ENGINE(HTML)
