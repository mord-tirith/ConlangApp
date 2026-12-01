#include "SavefileManager.hpp"
#include <iostream>

int main(int ac, char** av) {

	if (ac != 2) {
		std::cerr << "Error: run with single arument 'database file name'\n";
		return 1;
	}
	SavefileManager db;

	if (db.create(av[1]))
		std::cout << "Database created\n";
	else
		std::cerr << "Database creation failed\n";

	return 0;
}
