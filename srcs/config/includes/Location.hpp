#ifndef LOCATION_HPP
#define LOCATION_HPP

#include <vector>
#include <string>

class   Location
{
        private:
                //HERE WE HAVE ALL OF THE NEEDED VALUES OF A LOCATION BLOCK.
                //UNSURE WHICH VALUES ARE SHARED WITH SERVER BLOCKS.
                std::string     _root_dir;
                int             _max_size;
                bool            _autoindex;
                //HERE EACH MEMBER OF METHODS IS ONE OF THESE, GET, POST, DELETE, EACH A STRING LITERAL.
                std::vector<std::string>        _methods;
                //ARE ERROR PAGES SAVED AS A VECTOR (THERE CAN BE MANY), OR IS THERE A VAR FOR EACH?
        public:
                //LIKELY HAVE TO ADD EXTRA CONSTRUCTORS (MAYBE).
                Location();
                Location(const Location &copy);
                Location &operator=(const Location &copy);
                ~Location();
};

#endif
