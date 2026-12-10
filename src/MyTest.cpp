// MY PERSONAL TEST. Not part of the project build.
#include <iostream>
#include "Routing.hpp"
#include "WebServSocket.hpp"

static void printHeader(const std::string& text)
{
	std::size_t totalWidth = 75;
	const std::string decorated = "< " + text + " >";

	if (decorated.size() >= totalWidth)
	{
		std::cout << decorated << '\n';
		return;
	}

	const std::size_t remaining = totalWidth - decorated.size();
	const std::size_t left = remaining / 2;
	const std::size_t right = remaining - left;  // gets the extra dash if odd

	std::cout <<BG<< std::string(left, '-') << decorated << std::string(right, '-') <<RESET<< '\n';
}

static void run(ServerConfig &server, const std::string &method, const std::string &path)
{
	HttpRequest req;
	req.method = method;
	req.path = path;

	Response res = HandleRequest(req, server);

	std::cout << "----Method: " << method << " | Path: " << path << " ----\n";
	if (res.status < 302)
		std::cout <<BB<< "### "<< res.status << " " << res.reason <<" ###"<<RESET<< "\n\n";
	else
		std::cout <<BR<< "### "<< res.status << " " << res.reason <<" ###"<<RESET<< "\n\n";

	// Next lines are just for Redirection
	auto it = res.headers.find("Location");
	if (it != res.headers.end())
		std::cout << "Location: " << it->second << "\n";
}

static void runMaxBody(ServerConfig &server, const std::string &method, const std::string &path, bool Bigger)
{
	HttpRequest req;
	req.method = method;
	req.path = path;
	if (Bigger)
		req.body.append(2048576, 's');

	Response res = HandleRequest(req, server);

	std::cout << "----Method: " << method << " | Path: " << path << " ----\n";
	if (res.status < 302)
		std::cout <<BB<< "### "<< res.status << " " << res.reason <<" ###"<<RESET<< "\n\n";
	else
		std::cout <<BR<< "### "<< res.status << " " << res.reason <<" ###"<<RESET<< "\n\n";
}

int Abdo_Tests(ServerConfig server)
{
	printHeader("Testing path Existance");
	run(server, "GET", "/"); // exists
	run(server, "GET", "spu/HelloWorld.html"); // doesn't exist

	printHeader("Testing None Implemented Methods");
	run(server, "GET", "/pages/about.html"); // Get works
	run(server, "PATCH", "/"); // Patch shouldn't Work

	printHeader("Testing Allowed Methods");
	run(server, "GET", "/"); // Get works
	run(server, "DELETE", "/about.html"); // Delete shouldn't Work

	printHeader("Testing Big Payloads");
	runMaxBody(server, "GET", "/", false); // Get works
	runMaxBody(server, "GET", "/", true); // Delete shouldn't Work

	printHeader("REDIRECT");
	run(server, "GET", "/pages");

	printHeader("");
	return 0;
}

