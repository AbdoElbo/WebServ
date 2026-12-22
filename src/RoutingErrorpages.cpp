/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   RoutingErrorpages.cpp                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aelbouaz <aelbouaz@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/17 18:27:08 by gekko             #+#    #+#             */
/*   Updated: 2026/12/22 19:42:57 by aelbouaz         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Routing.hpp"

std::string reasonPhrase(int code)
{
	switch (code)
	{
		// Success
		case 200: return "OK"; // Done
		case 201: return "Created";
		case 204: return "No Content";
		// Redirect
		case 301: return "Moved Permanently";
		case 302: return "Found";
		// Client Errors..
		case 400: return "Bad Request"; // done in the parsing
		case 403: return "Forbidden"; // should be in the configFile
		case 404: return "Not Found"; // Done
		case 405: return "Method Not Allowed"; // Done
		case 409: return "Conflict"; // Done
		case 413: return "Payload Too Large"; // Done
		// Server Errors..
		case 500: return "Internal Server Error"; // ...
		case 501: return "Not Implemented"; // Done
		case 504: return "Gateway Timeout";
		default:  return "Error";
	}
}

std::string buildErrorPage(int code, const std::string& reason)
{
	return "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"utf-8\">"
		"<title>" + std::to_string(code) + " " + reason + "</title>"
		"<style>body{font-family:sans-serif;text-align:center;margin-top:15vh;color:#333}"
		"h1{font-size:4rem;margin:0}</style></head>"
		"<body><h1>" + std::to_string(code) + "</h1><h2>" + reason + "</h2></body></html>";
}

Response makeError(int code)
{
	Response res;

	res.status = code;
	res.reason = reasonPhrase(code);
	res.headers["Content-Type"] = "text/html";
	res.body = buildErrorPage(code, res.reason);
	res.is_static = 1;
	return res;
}

Response SendLogOut(int code)
{
	Response res;

	res.status = code;
	res.reason = reasonPhrase(code);
	res.headers["Set-Cookie"] = "session_id=; Path=/; HttpOnly\r\n";
	res.headers["Location"] = "/pages/login/login.html";
	res.headers["Cache-Control"] = "no-store";
	res.headers["Content-Length"] = "0"; // skip if your server already adds it
	res.is_static = 1;
	return res;
}
