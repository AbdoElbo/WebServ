/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: jvan-ast <jvan-ast@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/10 16:26:48 by jukerste          #+#    #+#             */
/*   Updated: 2026/12/30 15:07:55 by jvan-ast         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Routing.hpp"
#include "WebServSocket.hpp"
#include "Config.hpp"
#include "HttpRequest.hpp"
#include "HttpRequestParser.hpp"

std::vector<ServerConfig> parser(std::string config_path)
{
	std::vector<std::string> tokens = tokenize(config_path);
	std::vector<ServerConfig> servers = parse_config(tokens);
	std::cout << "Successfully parsed " << servers.size() << " server block(s) from " << config_path << "!\n";
	if (servers.empty())
	{
		std::cerr << "Fatal Error: no server blocks found in " << config_path << std::endl;
		//throw error still have to do
	}
	return servers;
}



int main(int argc, char **argv)
{
	std::string config_path;
	std::vector<ServerConfig> servers;
	if (argc > 1)
		config_path = argv[1];
	else
		config_path = "webserv.config";

	try
	{
		std::vector<ServerConfig> servers = parser(config_path);
		WebServSocket Server(servers);
		Server.set_listening_socket();
		Server.server_poll();
	}

	catch(const std::exception &e)
	{
		std::cerr << "Fatal Error: " << e.what() << std::endl;
		return (1);
	}
	return (0);
}
