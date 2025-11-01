/*
Project04 (proj04.cpp)
*/

#include <bits/stdc++.h>
#include <pthread.h>
#include <string>
#include <vector>
using namespace std;

//object to represent inventory items
struct Item{
    unsigned int prodID;
    double price;
    unsigned int quantity;
    string description;
};

//object to represent an order
struct Order {
    unsigned int custID;
    unsigned int prodID;
    unsigned int quantity;
};

//Global data
static unordered_map<unsigned int, Item> inventory;
static vector<Order> orders;

//Helper function strip (Got this from my proj03)
std::string strip(const std::string& str){
    size_t first = str.find_first_not_of(' \n\t\r');
    if (first == std::string::npos) return ""; // All spaces
    size_t last = str.find_last_not_of(' \n\t\r');
    return str.substr(first, (last - first + 1));
}

//Format price to 2 decimals and strip the 0 at the end
std::string format_price(double price){
    ostringstream oss;
    oss << fixed << setprecision(2) << price;
    std::string s = oss.str();

    //Strip trailing 0
    s.erase(s.find_last_not_of('0') + 1, string::npos);
    //Strip decimal point '.' if the decimal part is removed
    if (!s.empty() && s.back() == '.'){
        s.pop_back();
    }

    return s;
}

void* producer_thread(void* arg){
    (void) arg;
    //Open orders file
    //If file is missing, skip
    ifstream in_file("orders");
    if (!in_file.is_open()) pthread_exit(nullptr);

    //Read each line in file
    string line;
    while(getline(in_file, line)){
        line = strip(line);
        //Skip if line if line is empty
        if(line.empty()) continue;
        stringstream ss(line);
        unsigned int custID, prodID, quantity;
        if(!(ss >> custID >> prodID >> quantity)) continue; //Skip any malformed orders
        //Add into global vector orders
        orders.push_back(Order{custID, prodID, quantity});
    }
    in_file.close();
    pthread_exit(nullptr);
}

void* consumer_thread(void* arg){
    ofstream out_file("log");
    if (!out_file.is_open()) pthread_exit(nullptr);

    //Format by column like a table
    //Header row for readability
    out_file << left << setw(8) << "Customer" << " "
    << setw(8) << "Product" << " "
    << setw(30) << "Product Description" << " "
    << right << setw(8) << "Ordered" << " "
    << setw(16) << "Transaction" << " "
    << "Result" << endl;

    out_file << string(8+8+30+8+16+5+6, '_') << endl;

    for (const Order &order : orders){
        unsigned int custID = order.custID;
        unsigned int prodID = order.prodID;
        unsigned int quantity = order.quantity;
        //Get an iterator to point at an item in inventory map; unordered_map<unsigned int, Item>
        auto it = inventory.find(prodID); //Item object
        string description = "Unknown Product";
        double transaction_amount = 0.0;
        string result = ""; //Default rejected

        //if it (iterator) is found in inventory
        if (it != inventory.end()){
            //get map's value (Item) in <unsigned int, Item>
            Item &item = it->second;
            description = item.description;
            //Check to see if inventory has enough quantity of items (item.quantity)
            //to fill order quantity (quantity)
            if (item.quantity >= quantity){
                item.quantity -= quantity;
                transaction_amount = quantity * item.price;
                result = "Filled";
            } else {
                result = "Rejected (not enough stock)";
            }
        }

        //description can only have 30 characters
        //Enforce that:
        string short_description = description;
        if (short_description.size() > 30) short_description = short_description.substr(0,30);

        //format transaction amount (double)
        ostringstream formatted_amount;
        if (transaction_amount > 0.0) {
            formatted_amount << "$" << fixed << setprecision(2) << transaction_amount;
        }

        //Log the info gathered
        out_file << left << setw(8) << custID << " "
        << setw(8) << prodID << " "
        << setw(30) << short_description << " "
        << right << setw(8) << quantity << " ";
    
        if (!formatted_amount.str().empty()) {
            out_file << left << setw(16) << formatted_amount.str() << " ";
        }

        if(!result.empty()){
            out_file << result;
        }

        out_file << endl;
    }

    //Close file
    out_file.close();
    pthread_exit(nullptr);
}

//Main
int main(){
    //Read inventory.old
    ifstream in_file("inventory.old");
    if (in_file.is_open()){
        string line;
        while(getline(in_file, line)){
            line = strip(line);
            if(line.empty()) continue;
            stringstream ss(line);
            unsigned int prodID;
            double price;
            unsigned int quantity;
            string description;
            
            //Skip if malformed
            ss >> prodID >> price >> quantity;
            if(ss.fail()) continue;
            getline(ss, description);
            description = strip(description);
            Item it{prodID, price, quantity, description};
            inventory[prodID] = it;
        }
        in_file.close();
    }

    //Producer thread
    pthread_t producer;
    if (pthread_create(&producer, nullptr, producer_thread, nullptr) != 0){
        cerr << "Thread Error: Failed to create producer thread" << endl;
        return 1;
    };
    if (pthread_join(producer, nullptr) != 0){
        cerr << "Thread Error: Failed to join producer thread" << endl;
        return 1;
    };

    //Consumer
    pthread_t consumer;
    if (pthread_create(&consumer, nullptr, consumer_thread, nullptr) != 0){
        cerr << "Thread Error: Failed to create consumer thread" << endl;
        return 1;
    };
    if (pthread_join(consumer, nullptr) != 0){
        cerr << "Thread Error: Failed to join consumer thread" << endl;
        return 1;
    };

    //Write to inventory.new
    ofstream out_file("inventory.new");
    if(!out_file.is_open()){
        cerr << "Error: Failed to open: inventory.new" << endl;
        return 1;
    }

    //Get the keys of inventory <unsigned int, Item>
    //Add to vector of keys
    vector<unsigned int> keys;
    //Push to front (based on example inventory.new)
    for (auto &item : inventory) keys.insert(keys.begin(), item.first);
    
    for (auto k: keys){
        const Item &item = inventory[k];
        out_file << left << setw(6) << item.prodID << " "
        << right << setw(5) << format_price(item.price) << " "
        << right << setw(5) << item.quantity << " "
        << left << setw(30) << item.description << endl;
    }

    out_file.close();
    return 0;
}