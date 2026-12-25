/**********************************************************************#
#   ________        __    __            Routing_helper.cpp             #
#  /  _____/  ____ |  | _|  | ______                                   #
# /   \  ____/ __ \|  |/ /  |/ /  _ \   By: <aelbouaz@student.42.fr>   #
# \    \_\  \  ___/|    <|    <  <_> )                                 #
#  \______  /\___  >__|_ \__|_ \____/   Created:                       #
#         \/     \/     \/    \/            2026/12/12 19:10:37        #
#                                                                      #
# *********************************************************************/

#include "Routing.hpp"

Response makeRedirect(const std::string &target)
{
	Response res;
	res.status = 301;
	res.reason = reasonPhrase(301);
	res.headers["Location"] = target;
    res.headers["Cache-Control"] = "no-store";
    res.is_static = 1;
	return res;
}

int	methodIsImplemented(std::string method)
{
	if (method != "GET" && method != "DELETE" && method != "POST")
		return 0;
	return 1;
}

int	methodIsAllowed(const LocationConfig *Loc, std::string method)
{
	for (std::size_t i = 0; i < Loc->allowed_methods.size(); i++)
	{
		if (method == Loc->allowed_methods[i])
			return 1;
	}
	return 0;
}

std::string getMimeType(const std::filesystem::path &p)
{
	std::string ext = p.extension().string();
	if (ext == ".html" || ext == ".htm")	return "text/html";
	if (ext == ".css")	return "text/css";
	if (ext == ".png")	return "image/png";
	if (ext == ".jpg" || ext == ".jpeg")	return "image/jpeg";
	if (ext == ".gif")	return "image/gif";
	if (ext == ".txt")	return "text/plain";
	return "application/octet-stream";
}

bool	hasDotDot(const std::string &path)
{
	std::istringstream	in(path);
	std::string			segment;

	while (std::getline(in, segment, '/'))
	{
		if (segment == "..")
			return true;
	}
	return false;
}

std::string response_to_string(const Response &res)
{
	std::ostringstream out;

	out << "HTTP/1.1 " << res.status << " " << res.reason << "\r\n";

	for (std::map<std::string, std::string>::const_iterator it = res.headers.begin();
		it != res.headers.end(); ++it)
	{
		if (it->first == "Content-Length")
			continue ; // we set it ourselves below
		out << it->first << ": " << it->second << "\r\n";
	}
	out << "Content-Length: " << res.body.size() << "\r\n";

	out << "\r\n";
	out << res.body;
	return (out.str());
}
