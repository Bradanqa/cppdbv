#pragma once

#include <pqxx/pqxx>
#include <iostream>
#include <sstream>
#include <vector>
#include <optional>

struct Client
{
   int id;
   std::string first_name;
   std::string last_name;
   std::optional<std::string> email;
   std::vector<std::string> phones;
};

class ClientManager
{
public:
   ClientManager(const std::string& conn_str);

   void createTables();

   int addClient(
      const std::string& first_name,
      const std::string& last_name,
      const std::optional<std::string>& email = std::nullopt);

   void addPhone(int client_id, const std::string& phone);

   void updateClient(
      int client_id,
      const std::string& first_name,
      const std::string& last_name,
      const std::optional<std::string>& email = std::nullopt);

   void removePhone(int client_id, const std::string& phone);
   void removeClient(int client_id);
   std::vector<Client> findClients(const std::string& query_value);

private:
   std::string connection_string;
   pqxx::connection conn;
};