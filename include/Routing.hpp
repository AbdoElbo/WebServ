/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Routing.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aelbouaz <aelbouaz@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/10/17 18:28:09 by gekko             #+#    #+#             */
/*   Updated: 2026/12/22 19:21:44 by aelbouaz         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include <string>
#include <map>
#include <vector>
#include <iostream>
#include <stdexcept>
#include "Config.hpp"
#include "HttpRequest.hpp"

#define NR "\033[0;31m"
#define NG "\033[0;32m"
#define NY "\033[0;33m"
#define NB "\033[0;34m"
#define NP "\033[0;35m"
#define BR "\033[1;31m"
#define BG "\033[1;32m"
#define BY "\033[1;33m"
#define BB "\033[1;34m"
#define BP "\033[1;35m"
#define GW "\033[0;39m"
#define RESET "\033[0m"

struct Response
{
	int			status;
	std::string	reason;
	std::map<std::string, std::string>	headers;
	std::string	body;
	int			is_static;
};

std::string	reasonPhrase(int code);
std::string	buildErrorPage(int code, const std::string& reason);
Response	makeError(int code);
Response	HandleRequest(HttpRequest &req, ServerConfig &SrvrConf);
int			Abdo_Tests(ServerConfig server);
Response	SendLogOut(int code);

Response	makeRedirect(const std::string &target);
int			methodIsImplemented(std::string method);
int			methodIsAllowed(const LocationConfig *Loc, std::string method);
std::string	getMimeType(const std::filesystem::path &p);
bool		hasDotDot(const std::string &path);
std::string	response_to_string(const Response &res);

