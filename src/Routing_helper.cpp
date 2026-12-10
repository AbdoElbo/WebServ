
#include "../include/Routing.hpp"
#include "../include/HttpRequest.hpp"

std::string response_to_string(const Response &res)
{
	std::ostringstream out;

	// 1. status line
	out << "HTTP/1.1 " << res.status << " " << res.reason << "\r\n";

	// 2. headers
	for (std::map<std::string, std::string>::const_iterator it = res.headers.begin();
		it != res.headers.end(); ++it)
	{
		if (it->first == "Content-Length")
			continue ; // we set it ourselves below
		out << it->first << ": " << it->second << "\r\n";
	}
	out << "Content-Length: " << res.body.size() << "\r\n";

	// 3. blank line, then the body
	out << "\r\n";
	out << res.body;
	return (out.str());
}
