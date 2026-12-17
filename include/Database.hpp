/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Database.hpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aelbouaz <aelbouaz@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 15:30:03 by aelbouaz          #+#    #+#             */
/*   Updated: 2026/12/15 15:30:34 by aelbouaz         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#pragma once
#include <map>
#include <string>

class Database : public std::map<std::string, std::string> // Username, Password
{
	public:
		Database();
		Database(const Database& other);
		Database& operator=(const Database& other);
		~Database();

};
