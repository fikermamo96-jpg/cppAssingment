#include "FileStorage.h"
#include <fstream>
#include <sstream>
#include <cstdlib>

using namespace std;

FileStorage::FileStorage(string file) : filename(file) {}

bool FileStorage::saveListings(LinkedList<Listing*>& list) {
    ofstream outFile(filename.c_str());
    if (!outFile.is_open()) return false;

    for (int i = 0; i < list.getSize(); i++) {
        Listing** itemPtr = list.get(i);
        if (itemPtr && *itemPtr) {
            Listing* item = *itemPtr;
            outFile << item->type << "," << item->id << "," << item->price << "," 
                    << item->location << "," << item->status << "," << item->ownerUsername << ",";
            
            if (item->type == TYPE_HOUSE) {
                House* h = (House*)item;
                outFile << h->bedrooms << "," << h->size << "\n";
            } else if (item->type == TYPE_CAR) {
                Car* c = (Car*)item;
                outFile << c->model << "," << c->condition << ","
                        << c->imgPath1 << "," << c->imgPath2 << ","
                        << c->ownershipDocPath << "," << c->bodyDocPath << "\n";
            }
        }
    }
    outFile.close();
    return true;
}

bool FileStorage::loadListings(LinkedList<Listing*>& list) {
    ifstream inFile(filename.c_str());
    if (!inFile.is_open()) return false;

    string line;
    while (getline(inFile, line)) {
        stringstream ss(line);
        string typeStr, idStr, priceStr, loc, statusStr, owner;
        if (!getline(ss, typeStr, ',')) continue;
        if (!getline(ss, idStr, ',')) continue;
        if (!getline(ss, priceStr, ',')) continue;
        if (!getline(ss, loc, ',')) continue;
        if (!getline(ss, statusStr, ',')) continue;
        if (!getline(ss, owner, ',')) continue;

        int type = atoi(typeStr.c_str());
        if (type == TYPE_HOUSE) {
            House* h = new House();
            h->id = atoi(idStr.c_str());
            h->price = atof(priceStr.c_str());
            h->location = loc;
            h->status = (ListingStatus)atoi(statusStr.c_str());
            h->ownerUsername = owner;
            string bedStr, sizeStr;
            getline(ss, bedStr, ',');
            getline(ss, sizeStr, ',');
            h->bedrooms = atoi(bedStr.c_str());
            h->size = atof(sizeStr.c_str());
            list.add(h);
        } else if (type == TYPE_CAR) {
            Car* c = new Car();
            c->id = atoi(idStr.c_str());
            c->price = atof(priceStr.c_str());
            c->location = loc;
            c->status = (ListingStatus)atoi(statusStr.c_str());
            c->ownerUsername = owner;
            string model, cond, i1, i2, od, bd;
            getline(ss, model, ',');
            getline(ss, cond, ',');
            getline(ss, i1, ',');
            getline(ss, i2, ',');
            getline(ss, od, ',');
            getline(ss, bd);
            c->model = model;
            c->condition = cond;
            c->imgPath1 = i1;
            c->imgPath2 = i2;
            c->ownershipDocPath = od;
            c->bodyDocPath = bd;
            list.add(c);
        }
    }
    inFile.close();
    return true;
}

bool FileStorage::saveAccounts(LinkedList<Account*>& list) {
    ofstream outFile("users.txt");
    if (!outFile.is_open()) return false;
    for (int i = 0; i < list.getSize(); i++) {
        Account** itemPtr = list.get(i);
        if (itemPtr && *itemPtr) {
            Account* acc = *itemPtr;
            // Replace pipe chars in docPath to avoid parsing issues
            string docPath = acc->documentPath;
            for(int j=0;j<(int)docPath.size();j++) if(docPath[j]==',') docPath[j]='|';
            outFile << acc->username << "," << acc->password << ","
                    << acc->role << "," << acc->status << "," << docPath << "\n";
        }
    }
    outFile.close();
    return true;
}

bool FileStorage::loadAccounts(LinkedList<Account*>& list) {
    ifstream inFile("users.txt");
    if (!inFile.is_open()) {
        list.add(new Account("admin", "admin123", ROLE_ADMIN));
        list.add(new Account("seller", "seller123", ROLE_SELLER));
        list.add(new Account("buyer", "buyer123", ROLE_BUYER));
        saveAccounts(list);
        return true;
    }

    string line;
    while (getline(inFile, line)) {
        stringstream ss(line);
        string user, pass, roleStr, statusStr, docPath;
        if (!getline(ss, user, ',')) continue;
        if (!getline(ss, pass, ',')) continue;
        if (!getline(ss, roleStr, ',')) continue;
        if (!getline(ss, statusStr, ',')) continue;
        getline(ss, docPath); // rest of line is the doc path

        Account* acc = new Account(user, pass, (UserRole)atoi(roleStr.c_str()));
        acc->status = (AccountStatus)atoi(statusStr.c_str());
        // Restore pipes to commas in docPath
        for(int j=0;j<(int)docPath.size();j++) if(docPath[j]=='|') docPath[j]=',';
        acc->documentPath = docPath;
        list.add(acc);
    }
    inFile.close();
    return true;
}


bool FileStorage::saveOrders(Queue<Inquiry*>& queue) {
    ofstream outFile("orders.txt");
    if (!outFile.is_open()) return false;
    // We need to iterate queue without emptying it, but Queue.h doesn't have an iterator.
    // So we pop and push to a temp queue, then push back.
    Queue<Inquiry*> tempQ;
    while(!queue.isEmpty()) {
        Inquiry* inq = queue.dequeue();
        outFile << inq->listingId << "," << inq->clientName << "," << inq->message << "\n";
        tempQ.enqueue(inq);
    }
    while(!tempQ.isEmpty()) {
        queue.enqueue(tempQ.dequeue());
    }
    outFile.close();
    return true;
}

bool FileStorage::loadOrders(Queue<Inquiry*>& queue) {
    ifstream inFile("orders.txt");
    if (!inFile.is_open()) return false;
    
    string line;
    while (getline(inFile, line)) {
        stringstream ss(line);
        string lidStr, client, msg;
        if (!getline(ss, lidStr, ',')) continue;
        if (!getline(ss, client, ',')) continue;
        if (!getline(ss, msg, ',')) continue;
        
        Inquiry* inq = new Inquiry(atoi(lidStr.c_str()), client);
        inq->message = msg;
        queue.enqueue(inq);
    }
    inFile.close();
    return true;
}
