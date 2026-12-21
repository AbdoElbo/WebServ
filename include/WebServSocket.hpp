#include "HttpRequest.hpp"
#include "exception"
#include "string"
#include <map>
#include <string>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <poll.h>
#include <vector>
#ifndef WEBSERVSOCKET_HPP
#define WEBSERVSOCKET_HPP
#include "Routing.hpp"

struct ClientState
{
	// bytes received so far for this client
	std::string buffer;
};

class WebServSocket
{
	public:
		WebServSocket(const char *PORT, std::vector<ServerConfig> Server);
		WebServSocket(const WebServSocket& other);
		WebServSocket& operator=(const WebServSocket& other);
		~WebServSocket();

		std::vector<char *>& build_cgi_env_entries(const HttpRequest &req, std::vector<char *> & envp);
		void set_listening_socket();
		void server_poll();
	private:
		std::vector<ServerConfig> SrvrConf;
		std::vector<pollfd>	pfds;
		std::map<int, int>	cgi_map_fds;
		std::map<int, ClientState>  clients;
		const char* 		PORT_NMBR;
		int 				listening_fd;
		int 				fd_count;
		void 				handle_client_request(int& pfd_i);
		void 				handle_new_connection();
		void 				del_from_pfds(int pfd_i);
		void 				add_to_pfds(int fd);
		void				process_connections();
		int					response_cgi(int fd, const HttpRequest& request);
		void				handle_cgi_response(std::map<int,int>::iterator resp);
		void 				close_client(int &pfd_i);


	class GetAddrInfoError : public std::exception {
		private:
			std::string message;
		public:
			GetAddrInfoError(std::string message) : message("GetAddrInfoError: pollserver: " + message) {}

			const char* what() const noexcept override {
				return ((message.c_str()));
			}
	};
	class ListeningError : public std::exception {
		public:
			const char* what() const noexcept override {
			return "Error getting listening socket";
		}
	};
};

#endif // WEB_SERV_SOCKET_HPP
