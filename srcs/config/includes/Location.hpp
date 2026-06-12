#ifndef LOCATION_HPP
#define LOCATION_HPP

#include <vector>
#include <string>

class   Location
{
        private:
                //HERE WE HAVE ALL OF THE NEEDED VALUES OF A LOCATION BLOCK.
                //UNSURE WHICH VALUES ARE SHARED WITH SERVER BLOCKS.
                std::string     root_dir;
                int             max_size;
                bool            autoindex;
                //HERE EACH MEMBER OF METHODS IS ONE OF THESE, GET, POST, DELETE, EACH A STRING LITERAL.
                std::vector<std::string>        methods;
                //ARE ERROR PAGES SAVED AS A VECTOR (THERE CAN BE MANY), OR IS THERE A VAR FOR EACH?
        public:
                //ADD CANON FORM.
                Location();
                //Location(const Location &copy);
                //Location &operator=(const Location &copy);
                ~Location();
};

#endif
