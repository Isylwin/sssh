#pragma once

#ifdef _WIN32
const char os_pathsep = ';';
const char os_sep = '\\';
#else
const char os_pathsep = ':';
const char os_sep = '/';
#endif
