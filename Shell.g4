grammar Shell;

input           : (builtin) EOF;

builtin         : EXIT | TYPE | ECHO | PWD | CD;


EXIT            : 'exit';
TYPE            : 'type';
ECHO            : 'echo';
PWD             : 'pwd';
CD              : 'cd';

WHITESPACE      : ' ';