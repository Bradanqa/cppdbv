#include "client_manager.h"


ClientManager::ClientManager(const std::string& conn_str)
   : connection_string(conn_str), conn(conn_str)
{
}

void ClientManager::createTables()
{
   pqxx::work txn(conn);
   txn.exec(R"(
        CREATE TABLE IF NOT EXISTS clients (
            id SERIAL PRIMARY KEY,
            first_name TEXT NOT NULL,
            last_name TEXT NOT NULL,
            email TEXT UNIQUE
        );
    )");
   txn.exec(R"(
        CREATE TABLE IF NOT EXISTS phones (
            id SERIAL PRIMARY KEY,
            client_id INTEGER REFERENCES clients(id) ON DELETE CASCADE,
            phone TEXT NOT NULL
        );
    )");
   txn.commit();
}

int ClientManager::addClient(
   const std::string& first_name,
   const std::string& last_name,
   const std::optional<std::string>& email)
{
   pqxx::work txn(conn);
   std::string email_str = email ? *email : "";
   bool has_email = email.has_value();

   pqxx::result res;
   if (has_email)
   {
      res = txn.exec_params(
         "INSERT INTO clients (first_name, last_name, email) VALUES ($1, $2, $3) RETURNING id;",
         first_name, last_name, email_str
      );
   }
   else
   {
      res = txn.exec_params(
         "INSERT INTO clients (first_name, last_name) VALUES ($1, $2) RETURNING id;",
         first_name, last_name
      );
   }
   int id = res[0][0].as<int>();
   txn.commit();
   return id;
}

void ClientManager::addPhone(int client_id, const std::string& phone)
{
   pqxx::work txn(conn);
   txn.exec_params(
      "INSERT INTO phones (client_id, phone) VALUES ($1, $2);",
      client_id, phone
   );
   txn.commit();
}

void ClientManager::updateClient(
   int client_id,
   const std::string& first_name,
   const std::string& last_name,
   const std::optional<std::string>& email)
{
   pqxx::work txn(conn);
   if (email.has_value())
   {
      txn.exec_params(
         "UPDATE clients SET first_name = $1, last_name = $2, email = $3 WHERE id = $4;",
         first_name, last_name, *email, client_id
      );
   }
   else
   {
      txn.exec_params(
         "UPDATE clients SET first_name = $1, last_name = $2, email = NULL WHERE id = $3;",
         first_name, last_name, client_id
      );
   }
   txn.commit();
}

void ClientManager::removePhone(int client_id, const std::string& phone)
{
   pqxx::work txn(conn);
   txn.exec_params(
      "DELETE FROM phones WHERE client_id = $1 AND phone = $2;",
      client_id, phone
   );
   txn.commit();
}

void ClientManager::removeClient(int client_id)
{
   pqxx::work txn(conn);
   txn.exec_params("DELETE FROM clients WHERE id = $1;", client_id);
   txn.commit();
}

std::vector<Client> ClientManager::findClients(const std::string& query_value)
{
   pqxx::work txn(conn);
   std::vector<Client> results;

   pqxx::result res = txn.exec_params(R"(
        SELECT DISTINCT c.id, c.first_name, c.last_name, c.email
        FROM clients c
        LEFT JOIN phones p ON c.id = p.client_id
        WHERE c.first_name ILIKE $1
           OR c.last_name ILIKE $1
           OR c.email ILIKE $1
           OR p.phone ILIKE $1;
    )", "%" + query_value + "%");

   for (const auto& row : res)
   {
      Client client;
      client.id = row["id"].as<int>();
      client.first_name = row["first_name"].as<std::string>();
      client.last_name = row["last_name"].as<std::string>();

      if (!row["email"].is_null()) {
         client.email = row["email"].as<std::string>();
      }

      // Загружаем телефоны
      pqxx::result phone_res = txn.exec_params(
         "SELECT phone FROM phones WHERE client_id = $1;",
         client.id
      );
      for (const auto& p_row : phone_res) {
         client.phones.push_back(p_row["phone"].as<std::string>());
      }

      results.push_back(client);
   }

   txn.commit();
   return results;
}