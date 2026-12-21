#include "WebServSocket.hpp"
#include <algorithm>
#include <cstring>
#include <exception>
#include <iostream>
#include <sstream>
#include <fstream>
#include <sys/poll.h>
#include <unistd.h>
#include "helper_func.h"
#include "HttpRequest.hpp"
#include "HttpRequestParser.hpp"
#include "Routing.hpp"
#include <fcntl.h>


WebServSocket::WebServSocket(const char *PORT, std::vector<ServerConfig> Server): SrvrConf(Server)
		,PORT_NMBR(PORT), fd_count(0)
{}

WebServSocket::~WebServSocket()
{}

void WebServSocket::server_poll(){
	for(;;) {
		int poll_count = poll(pfds.data(), fd_count, -1);

		if (poll_count == -1) {
			perror("poll");
			exit(1);
		}
		// Run through connections looking for data to read
		process_connections();
	}
}

void WebServSocket::handle_cgi_response(std::map<int,int>::iterator resp)
{
	int cgi_read_fd = resp->first;
	int client_fd = resp->second;

	std::string cgi_response(parse_cgi_response(cgi_read_fd));
	close(cgi_read_fd);

	if (!cgi_response.empty())
	{
		sendall(client_fd, const_cast<char *>(cgi_response.c_str()), static_cast<int>(cgi_response.size()));
	}

	std::vector<pollfd>::iterator found = std::find_if(pfds.begin(), pfds.end(), [&](pollfd& x)
	{
		return x.fd == cgi_read_fd;
	});
	if (found != pfds.end())
		del_from_pfds(static_cast<int>(found - pfds.begin()));
	cgi_map_fds.erase(resp);
}

void WebServSocket::process_connections()
{
	std::map<int,int>::iterator resp;

	for (int it = 0; it < fd_count; it++) {
		if (pfds[it].revents & (POLLNVAL | POLLERR))
		{
			cgi_map_fds.erase(pfds[it].fd);
			del_from_pfds(it);
			--it;
			continue;
		}

		// Check if someone's ready to read or hang up
		if (pfds[it].revents & (POLLIN | POLLHUP)) {
			if (listener_to_server.find(pfds[it].fd) != listener_to_server.end())
			{
				// Any registered listener fd accepts a new client
				handle_new_connection(pfds[it].fd);
			}
			else if ((resp = cgi_map_fds.find(pfds[it].fd)) != cgi_map_fds.end())
			{
				handle_cgi_response(resp);
			}
			else
			{
				handle_client_request(it);
			}
		}
	}
}

void WebServSocket::del_from_pfds(int pfd_i)
{
	pfds[pfd_i] = pfds[fd_count-1];

	pfds.erase(pfds.end() - 1); // here might go some stuff wrong;
	(fd_count)--;
}

static void	build_cgi_env_entries(const HttpRequest &req, const std::string &content_type, const std::string &content_length, const std::string &script_path, const std::string &server_name, const std::string &server_port, std::vector<std::string> &env_entries)
{
	env_entries.push_back("GATEWAY_INTERFACE=CGI/1.1");
	env_entries.push_back("SERVER_PROTOCOL=" + req.http_version);
	env_entries.push_back("REQUEST_METHOD=" + req.method);
	env_entries.push_back("QUERY_STRING=" + req.query_str);
	env_entries.push_back("CONTENT_TYPE=" + content_type);
	env_entries.push_back("CONTENT_LENGTH=" + content_length);
	env_entries.push_back("SCRIPT_FILENAME=" + script_path);
	env_entries.push_back("PATH_INFO=");
	env_entries.push_back("SERVER_NAME=" + server_name);
	env_entries.push_back("SERVER_PORT=" + server_port);
	env_entries.push_back("SCRIPT_NAME=" + req.path);
}

int	WebServSocket::response_cgi(int fd, const HttpRequest& req)
{
	int	pid;
	int cgi_in[2];
	int cgi_out[2];
	pipe(cgi_in);
	pipe(cgi_out);

	add_to_pfds(cgi_out[0]);
	cgi_map_fds.insert({cgi_out[0], fd});
	
	pid = fork();
	if (pid < 0)
	{
		close(cgi_in[0]);
		close(cgi_in[1]);
		close(cgi_out[0]);
		close(cgi_out[1]);
		return (-1);
	}
	
	if (pid == 0)
	{
		chdir("www");
		std::string rel_path;
		if (!req.path.empty() && req.path[0] == '/')
		{
			rel_path = req.path.substr(1);
		}
		else
		{
			rel_path = req.path;
		}
		std::string script_path = "./" + rel_path;
		close(cgi_in[1]);
		close(cgi_out[0]);
		listen_pipe(cgi_in[0]);
		write_pipe(cgi_out[1]);
		
		std::string content_type;
		std::map<std::string, std::string>::const_iterator ct_it = req.headers.find("content-type");
		if (ct_it != req.headers.end())
		{
			content_type = ct_it->second;
		}

		std::string content_length;
		std::map<std::string, std::string>::const_iterator cl_it = req.headers.find("content-length");
		if (cl_it != req.headers.end() && !cl_it->second.empty())
		{
			content_length = cl_it->second;
		}
		else
		{
			content_length = std::to_string(req.body.size());
		}

		std::string server_name;
		if (!SrvrConf.empty() && !SrvrConf[0].host_ip.empty())
		{
			server_name = SrvrConf[0].host_ip;
		}
		else
		{
			std::map<std::string, std::string>::const_iterator host_it = req.headers.find("host");
			if (host_it != req.headers.end())
			{
				server_name = host_it->second;
			}
		}
		std::string server_port;
		if (!SrvrConf.empty())
		{
			server_port = std::to_string(SrvrConf[0].port); // or keep as-is only if .port is already std::string
		}
		
		std::vector<std::string> env_entries;
		build_cgi_env_entries(req, content_type, content_length, script_path, server_name, server_port, env_entries);
		
		std::vector<char *> envp;
		envp.reserve(env_entries.size() + 1);
		for (size_t i = 0; i < env_entries.size(); ++i)
		{
			envp.push_back(const_cast<char *>(env_entries[i].c_str()));
		}
		envp.push_back(nullptr);

		const char *command[] = {script_path.c_str(), nullptr};
		execve(command[0], const_cast<char *const *>(command), envp.data());
		perror("execve");
		_exit(1);
	}

	// Parent process: close unused ends, send POST/request body to child stdin, then close write end
	close(cgi_out[1]);
	close(cgi_in[0]);
	if (!req.body.empty())
	{
		size_t total_written = 0;
		while (total_written < req.body.size())
		{
			ssize_t written = write(cgi_in[1],
				req.body.data() + total_written,
				req.body.size() - total_written);
			if (written <= 0)
			{
				if (written < 0 && errno == EINTR)
				{
					continue;
				}
				break;
			}
			total_written += static_cast<size_t>(written);
		}
	}
	close(cgi_in[1]);
	return (pid);
}

void WebServSocket::close_client(int &pfd_i)
{
	int fd = pfds[pfd_i].fd;

	clients.erase(fd);
	close(fd);
	del_from_pfds(pfd_i);
	--pfd_i;
}

// static bool request_is_complete(const std::string &buf)
// {
// 	size_t header_end = buf.find("\r\n\r\n");
// 	if (header_end == std::string::npos)
// 		return (false); // headers not finished yet

// 	std::string head = buf.substr(0, header_end);
// 	for (size_t i = 0; i < head.length(); ++i)
// 		head[i] = std::tolower(head[i]);

// 	size_t body_start = header_end + 4;

// 	if (head.find("transfer-encoding: chunked") != std::string::npos)
// 		return (buf.find("0\r\n\r\n", body_start) != std::string::npos);

// 	size_t cl = head.find("content-length:");
// 	if (cl != std::string::npos)
// 	{
// 		size_t len = std::strtoul(head.c_str() + cl + 15, NULL, 10);
// 		return (buf.size() >= body_start + len);
// 	}
// 	return (true); // no body expected
// }

void WebServSocket::handle_client_request(int &pfd_i)
{
	char buf[1000];    // Buffer for request data
	int nbytes = recv(pfds[pfd_i].fd, buf, sizeof buf, 0);
	int sender_fd = pfds[pfd_i].fd;

	if (nbytes <= 0) 
	{ // Got error or connection closed by client
		if (nbytes == 0)
			std::cout << "pollserver: socket" << sender_fd << "hung up\n" ;
		else
			perror("recv");
		close_client(pfd_i);
		return;
	}

	std::string &client_buf = clients[sender_fd].buffer;
	client_buf.append(buf, nbytes);

	std::string raw;
	try
	{
		HttpRequest parsed = HttpRequestParser::parse(client_buf);
		Response res(HandleRequest(parsed, SrvrConf[0]));
		if (res.is_static)
		{
			raw = response_to_string(res);
			client_buf.clear();
			if (sendall(sender_fd, raw.data(), raw.length()) == -1)
				close_client(pfd_i);
		}
		else
		{
			std::cout << "pollserver: recv from fd " << sender_fd << ": " << std::string_view(buf, nbytes);;
			client_buf.clear();
			response_cgi(sender_fd, parsed);
			return;
		}
	}
	catch(const std::exception& e)
		{std::cerr << e.what() << '\n';}
}

void WebServSocket::add_to_pfds(int fd)
{
	pollfd new_pfd;
	new_pfd.fd = fd;
	new_pfd.events = POLLIN; // Check ready-to-read
	new_pfd.revents = 0;

	pfds.push_back(new_pfd);
	(fd_count)++;
}

void WebServSocket::handle_new_connection(int listener_fd)
{
	struct sockaddr_storage remoteaddr; // Client address
	socklen_t addrlen;
	int newfd;  // Newly accept()ed socket descriptor
	char remoteIP[INET6_ADDRSTRLEN];

	addrlen = sizeof remoteaddr;
	newfd = accept(listener_fd, (struct sockaddr *)&remoteaddr,
			&addrlen);

	if (newfd == -1) {
		perror("accept");
	} else {
		add_to_pfds(newfd);
		std:: cout 	<<	"pollserver: new connection from"
					<< inet_ntop2(&remoteaddr, remoteIP, sizeof remoteIP)
					<<	" in on socket "
					<< newfd << "\n";
	}
}

void WebServSocket::set_listening_socket()
{
	int yes = 1;
	int rv;
	addrinfo hints, *ai, *p;

	listener_to_server.clear();

	for (size_t i = 0; i < SrvrConf.size(); ++i)
	{
		int listener = -1;
		std::string port_str = std::to_string(SrvrConf[i].port);

		memset(&hints, 0, sizeof hints);
		hints.ai_family = AF_INET;
		hints.ai_socktype = SOCK_STREAM;
		hints.ai_flags = AI_PASSIVE;

		if ((rv = getaddrinfo(NULL, port_str.c_str(), &hints, &ai)) != 0)
			throw GetAddrInfoError(gai_strerror(rv));

		for (p = ai; p != NULL; p = p->ai_next)
		{
			listener = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
			if (listener < 0)
				continue;

			setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int));

			if (bind(listener, p->ai_addr, p->ai_addrlen) < 0)
			{
				close(listener);
				listener = -1;
				continue;
			}
			break;
		}

		freeaddrinfo(ai);

		if (p == NULL || listener < 0)
			throw ListeningError();

		if (listen(listener, 10) == -1)
		{
			close(listener);
			throw ListeningError();
		}

		pollfd new_listener;
		new_listener.fd = listener;
		new_listener.events = POLLIN;
		pfds.push_back(new_listener);
		fd_count++;

		listener_to_server[listener] = i;
		std::cout << "Initializing server on port: " << port_str << std::endl;
	}

	if (!listener_to_server.empty())
		this->listening_fd = listener_to_server.begin()->first;
}
