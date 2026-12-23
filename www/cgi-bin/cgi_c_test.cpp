// #include <iostream>

// using namespace std;

// void send_CGI_header(){
//     cout << "Content-type: text/html\n";
//     cout << "\n"; // this blank line is a necessary part of the CGI protocol.
// }
// void send_contents(){
//     cout << "<!doctype html>\n";
//     cout << "<html>\n";
//     cout << "<title>HelloWAZAAAAAAA</title>\n";
//     cout << "<p>Hello, world!\n";
//     // C strings can, with care, contain double-quote characters, newlines, etc.
//     cout << "<p><a href=\"http://validator.w3.org/check?uri=referer\">";
//     cout << "Valid.</a>\n";
//     cout << "</html>\n";
//     cout << endl;
// }

// int main(){
//     send_CGI_header();
//     send_contents();
//     return 0;
// }

#include <cstdlib>
#include <iostream>
#include <string>

static std::string get_env_or_empty(const char *name)
{
	const char *val = std::getenv(name);
	if (val != nullptr)
	{
		return std::string(val);
	}
	return std::string();
}

static std::string read_request_body(const std::string &clen_str)
{
	if (clen_str.empty())
	{
		return std::string();
	}
	size_t len = std::stoul(clen_str);
	if (len == 0)
	{
		return std::string();
	}
	std::string body(len, '\0');
	std::cin.read(&body[0], static_cast<std::streamsize>(len));
	std::streamsize got = std::cin.gcount();
	if (got < 0)
	{
		return std::string();
	}
	body.resize(static_cast<size_t>(got));
	return body;
}

int main()
{
	std::string method = get_env_or_empty("REQUEST_METHOD");
	std::string query = get_env_or_empty("QUERY_STRING");
	std::string ctype = get_env_or_empty("CONTENT_TYPE");
	std::string clen = get_env_or_empty("CONTENT_LENGTH");
	std::string body = read_request_body(clen);

	std::cout << "Content-Type: text/html\r\n\r\n";
	std::cout << "<!doctype html>\n<html><body>\n";
	std::cout << "<h1>CGI Environment Check</h1>\n";
	std::cout << "<p>REQUEST_METHOD: " << method << "</p>\n";
	std::cout << "<p>QUERY_STRING: " << query << "</p>\n";
	std::cout << "<p>CONTENT_TYPE: " << ctype << "</p>\n";
	std::cout << "<p>CONTENT_LENGTH: " << clen << "</p>\n";
	std::cout << "<p>BODY: " << body << "</p>\n";
	std::cout << "</body></html>\n";
	return 0;
}