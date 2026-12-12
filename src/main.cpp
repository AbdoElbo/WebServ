/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aelbouaz <aelbouaz@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/10 16:26:48 by jukerste          #+#    #+#             */
/*   Updated: 2026/12/12 17:12:36 by aelbouaz         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Routing.hpp"
#include "WebServSocket.hpp"
#include "Config.hpp"
#include "HttpRequest.hpp"
#include "HttpRequestParser.hpp"
#include "Parser.hpp"

static std::string URLDecoder(std::string EncodedStr)
{
	std::string	Decodedstr;

	Decodedstr.reserve(EncodedStr.size());
	for (size_t i = 0; i < EncodedStr.size();)
	{
		if (EncodedStr[i] == '%' && i + 2 < EncodedStr.size()
			&& std::isxdigit(static_cast<unsigned char>(EncodedStr[i + 1]))
			&& std::isxdigit(static_cast<unsigned char>(EncodedStr[i + 2])))
		{
			std::string substr(EncodedStr.substr(i + 1, 2));
			unsigned int number = std::stoi(substr, nullptr, 16);
			Decodedstr += static_cast<char>(number);
			i += 3;
		}
		else
		{
			Decodedstr += EncodedStr[i];
			i++;
		}
	}
	return (Decodedstr);
}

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
		std::cout << "Successfully parsed " << servers.size() << " server block(s) from " << config_path << "!\n";

		std::string port_str = std::to_string(servers[0].port);
		WebServSocket Server(port_str.data(), servers);
		Server.set_listening_socket();
		std::cout << "Initializing server on port: " << port_str << "\n";
		std::puts("pollserver: waiting for connections...");
		// Abdo_Tests(servers[0]);
		std::string Decoded = URLDecoder("http%3A%2F%2Flocalhost%3A8040%2Fpages");
		std::cout << "Decoded: " << Decoded << std::endl;
		Server.server_poll();
	}

	catch(const std::exception &e)
	{
		std::cerr << "Fatal Error: " << e.what() << std::endl;
		return (1);
	}
	return (0);
}
