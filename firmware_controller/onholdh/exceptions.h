#pragma once

#include <exception>

class FirmwareException : public std::exception {

public:

 FirmwareException ( ) throw ( ) { } ;

 ~FirmwareException ( ) throw ( ) { } ;

 const char *what ( ) const throw ( ) { return message; }

private:

 static const char message[] ;

} ;

const char FirmwareException::message[] = "Throwing Unk Message!" ;
