/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Database.cpp                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: aelbouaz <aelbouaz@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/15 15:29:53 by aelbouaz          #+#    #+#             */
/*   Updated: 2026/12/15 15:29:54 by aelbouaz         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "Database.hpp"

Database::Database()
{}

Database::~Database()
{}

Database::Database(const Database& other) : std::map<std::string, std::string>(other)
{}

Database& Database::operator=(const Database& other)
{
	if (this != &other)
		std::map<std::string, std::string>::operator=(other);
	return *this;
}
