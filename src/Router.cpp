/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Router.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aelbouaz <aelbouaz@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/17 18:27:08 by gekko             #+#    #+#             */
/*   Updated: 2026/12/29 16:57:27 by aelbouaz         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Routing.hpp"

static bool locationMatches(const std::string &urlPath, std::string &TempPath)
{
	// the URL must start with the location path
	if (urlPath.compare(0, TempPath.size(), TempPath) != 0)
		return false;

	// then the match must end on a segment boundary
	if (urlPath.size() == TempPath.size())
		return true;   // exact match: /uploads == /uploads
	if (TempPath.back() == '/')
		return true;  // location is "/", so everything under it matches
	return urlPath[TempPath.size()] == '/'; // next char must be '/', so /uploads/x yes, /uploadsss no
}

static LocationConfig* findLocation(ServerConfig &SrvrConf, std::string Path)
{
	LocationConfig *best = nullptr;

	for (long unsigned i = 0; i < SrvrConf.locations.size(); i++)
	{
		LocationConfig &temp = SrvrConf.locations[i];
		// line underneath checks if PATH starts with temp.path
		// for example:
		//	Path = /uploads/folder1/sup/cat.png
		// temp.path = /uploads/folder1/
		// so up to temp.path.size(), Path does match temp.path, thus Location does exist
		if (locationMatches(Path, temp.path))
		{
			if (best == nullptr || temp.path.size() > best->path.size())
				best = &temp;
		}
	}
	return best;
}

static Response returnRequestedPage(const std::filesystem::path &p, bool is_static, const std::string& cookie )
{
	Response res;

	std::ifstream in(p, std::ios::binary);
	if (!in.is_open())
		return makeError(403);

	std::stringstream buffer;
	buffer << in.rdbuf();
	res.status = 200;
	res.reason = "OK";
	res.is_static = is_static;
	res.headers["Content-Type"] = getMimeType(p);
	res.headers["Content-Length"] = buffer.str().size();
	if (cookie != "")
		res.headers["Set-Cookie"] = "session_id=" + cookie + "; Path=/; HttpOnly";
	res.body = buffer.str();
	return res;
}

static std::map<std::string,std::string> parseForm(const std::string &body)
{
	std::map<std::string,std::string> fields;
	std::istringstream in(body);
	std::string temp;

	while(std::getline(in, temp, '&'))
	{
		size_t eq = temp.find('=');
		if (eq == std::string::npos)
			continue;
		fields[temp.substr(0, eq)] = temp.substr(eq + 1);
	}
	return fields;
}

static Response	CheckFileExistance(ServerConfig &SrvrConf , const HttpRequest &req)
{
	std::string realpath = req.path;
	const std::string prefix = "/cgi-bin/";
	int		is_static = 1;

	if (!realpath.compare(0, prefix.length(), prefix))
		is_static = 0;
	while (!realpath.empty() && realpath[0] == '/')
		realpath.erase(0, 1);
	std::filesystem::path p = std::filesystem::path(SrvrConf.root) / realpath;
	if (!std::filesystem::exists(p))
		return makeError(404);
	if (std::filesystem::is_regular_file(p))
	{
		std::string cookie = "";

		// LOGGING IN
		if (p == "./www/pages/login/login.html" && req.method == "POST")
		{
			auto fields = parseForm(req.body);
			std::string username = fields["username"];
			std::string password = fields["password"];
			auto found = SrvrConf.LoginDatabase.find(username);
			if (found == SrvrConf.LoginDatabase.end() || found->second != password)
				return makeError(403);
			cookie = username + ":LOL:" + password;
			SrvrConf.CurrentSession = cookie;
		}
		// SIGNING UP
		else if (p == "./www/pages/login/signup.html" && req.method == "POST")
		{
			auto fields = parseForm(req.body);
			std::string username = fields["username"];
			std::string password = fields["password"];
			auto found = SrvrConf.LoginDatabase.find(username);
			if (found != SrvrConf.LoginDatabase.end())
				return makeError(409);
			cookie = username + ":LOL:" + password;
			SrvrConf.LoginDatabase.insert(std::make_pair(username, password));
			SrvrConf.Sessions.insert(std::make_pair(cookie, username));
			SrvrConf.CurrentSession = cookie;
		}
		else if (p == "./www/pages/login/logout.html")
		{
			SrvrConf.CurrentSession = "";
			return SendLogOut(302);
		}
		return returnRequestedPage(p, is_static, cookie);
	}
	else if (std::filesystem::is_directory(p))
	{
		if (p.string() == "./www/")
			return returnRequestedPage("./www/pages/static/index.html", is_static, "");
		return makeRedirect("/pages/static/index.html");
	}
	return makeError(404);
}

Response HandleRequest(HttpRequest &req, ServerConfig &SrvrConf)
{
	// for (auto it = req.headers.begin(); it != req.headers.end(); it++)
	// {
		// if ((*it).first == "cookie")
		// 	std::cout << "Cookie : " << (*it).second << std::endl;
	// }
	if (SrvrConf.CurrentSession == ""
		&& req.path.starts_with("/pages/dynamic"))
		return makeError(403);
	if (!SrvrConf.CurrentSession.empty()
		&& req.path.starts_with("/pages/static"))
	{
		// subpath here is what comes after static/ then i append it to dynamic and redirect there
		std::string subpath(req.path.substr(13, req.path.size() - 13));
		return makeRedirect("/pages/dynamic" + subpath);
	}
	// if (req.path != "/pages/style.css" && req.path != "/favicon.ico")
	// {
		// std::cout << req.method << " " << req.path << std::endl;
		// for (std::map<std::string, std::string>::const_iterator it = req.headers.begin();
		// 	it != req.headers.end(); ++it)
		// 	std::cout << "[" << it->first << "] = [" << it->second << "]" << std::endl;
	// 	std::cout << "Content-Type: " << req.headers["content-type"] <<RESET<< std::endl;
	// 	std::cout << "Body Size: " << req.body.size() <<RESET<< std::endl;
	// 	std::cout << "-----------------------------------------------" <<RESET<< std::endl;
	// }
	if (hasDotDot(req.path))
		return makeError(400); // Sure thing Buddy
	LocationConfig* Loc = findLocation(SrvrConf, req.path);
	if (!Loc)
		return makeError(404); // Path doesn't exist thus 404
	if (Loc->redirect_url)
		return makeRedirect(*Loc->redirect_url);

	if (!methodIsImplemented(req.method))
		return makeError(501); // Method Not Implemented
	if (!methodIsAllowed(Loc, req.method))
		return makeError(405); // Method Not Allowed
	if (SrvrConf.client_max_body < req.body.size())
		return makeError(413); // Max Body Exceeded
	return CheckFileExistance(SrvrConf, req);
}
