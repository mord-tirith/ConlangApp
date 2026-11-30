/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   DatabaseTest.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mord </var/spool/mail/mord>                +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/30 17:29:11 by mord              #+#    #+#             */
/*   Updated: 2026/11/30 17:29:11 by mord             ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "DatabaseManager.hpp"
#include <iostream>

int main(int ac, char** av) {

	if (ac != 2) {
		std::cerr << "Error: run with single arument 'database file name'\n";
		return 1;
	}
	DatabaseManager db;

	if (db.create(av[1]))
		std::cout << "Database created\n";
	else
		std::cerr << "Database creation failed\n";

	return 0;
}
