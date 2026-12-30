/* ************************************************************************** */
/*                                                                            */
/*                                                        ::::::::            */
/*   HttpRequestParser.hpp                              :+:    :+:            */
/*                                                     +:+                    */
/*   By: jvan-ast <jvan-ast@student.42.fr>            +#+                     */
/*                                                   +#+                      */
/*   Created: 2026/10/19 15:57:21 by jukerste      #+#    #+#                 */
/*   Updated: 2026/12/17 14:11:25 by jukerste      ########   odam.nl         */
/*                                                                            */
/* ************************************************************************** */

#pragma once

#include "HttpRequest.hpp"
#include <algorithm>
#include <stdexcept>
#include <sstream>
#include <string>
#include <cctype>

class HttpRequestParser
{
	private:
		static void parse_request_line(const std::string &line, HttpRequest &request);
		static void split_uri(HttpRequest &request);
		static void parse_header(const std::string &line, HttpRequest &request);
		static void parse_query_str(const std::string &query_str, HttpRequest &request);
		static void validate_request(const HttpRequest &request);
		static std::string decode_chunked_body(const std::string &raw_body);
	public:
		static HttpRequest parse(const std::string &raw_data); // Main function to parse a raw HTTP request string
};
