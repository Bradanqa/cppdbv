#include <iostream>
#include <iomanip>
#include <Windows.h>

#include "client_manager.h"


void printClient(const Client& c)
{
   std::cout << "ID: " << c.id << "\n";
   std::cout << "Name: " << c.first_name << " " << c.last_name << "\n";
   std::cout << "Email: " << (c.email ? *c.email : "N/A") << "\n";
   std::cout << "Phones: ";
   if (c.phones.empty()) {
      std::cout << "none";
   }
   else {
      for (size_t i = 0; i < c.phones.size(); ++i) {
         if (i > 0) std::cout << ", ";
         std::cout << c.phones[i];
      }
   }
   std::cout << "\n---\n";
}

int main()
{
   SetConsoleCP(CP_UTF8);
   SetConsoleOutputCP(CP_UTF8);

   try
   {
      // Строка подключения к PostgreSQL
      std::string conn_str = "host=localhost port=5432 dbname=customer_db user=postgres password=123456";

      ClientManager cm(conn_str);

      // Создание таблиц
      cm.createTables();

      // Добавление клиентов
      int id1 = cm.addClient("Ivan", "Ivanov", "ivan@example.com");
      int id2 = cm.addClient("Petrova", "Petrova");

      // Добавление телефонов
      cm.addPhone(id1, "+79001234567");
      cm.addPhone(id1, "+79007654321");
      cm.addPhone(id2, "+79101112233");

      // Поиск по имени
      std::cout << "Search 'Ivan':\n";
      auto found = cm.findClients("Ivan");
      for (const auto& c : found) {
         printClient(c);
      }

      // Поиск по телефону
      std::cout << "Search '+79101112233':\n";
      found = cm.findClients("+79101112233");
      for (const auto& c : found) {
         printClient(c);
      }

      // Обновление клиента
      cm.updateClient(id2, "Maria", "Prohorova", "maria@example.com");

      // Удаление телефона
      cm.removePhone(id1, "+79007654321");

      // Удаление клиента
      cm.removeClient(id2);

      std::cout << "Done.\n";

   }
   catch (const std::exception& e)
   {
      std::cerr << "Error: " << e.what() << std::endl;
      return 1;
   }

   return 0;
}