/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Router.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aelbouaz <aelbouaz@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/17 18:27:08 by gekko             #+#    #+#             */
/*   Updated: 2026/12/12 19:29:53 by aelbouaz         ###   ########.fr       */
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

static Response returnRequestedPage(const std::filesystem::path &p, bool is_static)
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
	res.body = buffer.str();
	return res;
}

static Response	CheckFileExistance(const ServerConfig &SrvrConf , const HttpRequest &req)
{
	std::string realpath = req.path;
	const std::string prefix = "/cgi-bin/";
	int		is_static = 1;

	if (!realpath.compare(0, prefix.length(), prefix))
		is_static = 0;
	while (!realpath.empty() && realpath[0] == '/')
		realpath.erase(0, 1);
	std::filesystem::path p = std::filesystem::path(SrvrConf.root) / realpath;
	if (std::filesystem::exists(p))
	{
		if (std::filesystem::is_regular_file(p))
			return returnRequestedPage(p, is_static);
		else if (std::filesystem::is_directory(p))
		{
			if (p.string() == "./www/")
				return returnRequestedPage("./www/pages/index.html", is_static);
			return makeRedirect("/pages/index.html");
		}
	}
	return makeError(404);
}

Response HandleRequest(HttpRequest &req, ServerConfig &SrvrConf)
{
	if (hasDotDot(req.path))
		return makeError(400); // Sure thing Buddy
	// std::cout <<BB<< "Req.path is: " << req.path <<RESET<< std::endl;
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
