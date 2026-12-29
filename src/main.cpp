/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aelbouaz <aelbouaz@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/10 16:26:48 by jukerste          #+#    #+#             */
/*   Updated: 2026/12/29 18:01:29 by aelbouaz         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Routing.hpp"
#include "WebServSocket.hpp"
#include "Config.hpp"
#include "HttpRequest.hpp"
#include "HttpRequestParser.hpp"

int main(int argc, char **argv)
{
	std::string config_path;
	if (argc > 1)
		config_path = argv[1];
	else
		config_path = "webserv.config";

	try
	{
		std::vector<std::string> tokens = tokenize(config_path);
		std::vector<ServerConfig> servers = parse_config(tokens);
		servers[0].LoginDatabase.insert(std::make_pair("abdo", "Abdo123"));
		servers[0].LoginDatabase.insert(std::make_pair("Jerome", "Jerome123"));
		servers[0].Sessions.insert(std::make_pair("abdo:LOL:Abdo123", "abdo"));
		servers[0].Sessions.insert(std::make_pair("Jerome:LOL:Jerome123", "Jerome"));
		servers[0].CurrentSession = "";
		std::cout << "Successfully parsed " << servers.size() << " server block(s) from " << config_path << "!\n";
		// for(auto it = servers[0].LoginDatabase.begin() ; it != servers[0].LoginDatabase.end(); it++)
		// 	std::cout <<BG<< "User: " << (*it).first << ", Pass: " << (*it).second << RESET<< std::endl;
		std::string port_str = std::to_string(servers[0].port);
		WebServSocket Server(port_str.data(), servers);
		Server.set_listening_socket();
		std::cout << "Initializing server on port: " << port_str << "\n";
		std::puts("pollserver: waiting for connections...");
		// Abdo_Tests(servers[0]);
		Server.server_poll();
	}

	catch(const std::exception &e)
	{
		std::cerr << "Fatal Error: " << e.what() << std::endl;
		return (1);
	}
	return (0);
}
