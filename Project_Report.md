# Project Report: Online Broker Management System

**DEBRE BERHAN UNIVERSITY**  
**COLLEGE OF COMPUTING SCIENCE**  
**DEPARTMENT OF SOFTWARE ENGINEERING**  

**Course Name:** Design and Analysis of Data Structure and Algorithm  
**Course Code:** SEng2022  

### Group Members:
| No | Name | ID |
|---|---|---|
| 1 | Ezra Behailu | DBU17001273 |
| 2 | Fiker Mamo | DBU1700671 |
| 3 | Firdos Abdu | DBU1700677 |
| 4 | Hosaena Anteneh | DBU1700766 |

**Submitted to:** Mr. Bekele

---

## 1. Introduction
In modern markets, buying and renting houses and cars are essential activities. The **Online Broker Management System** was developed to digitally manage and organize listings. It leverages core Data Structures and Algorithms to allow brokers to efficiently maintain items for sale or rent, while enabling buyers/renters to search and filter listings quickly.

## 2. Implemented Features
1. **Add Listing**: Brokers can add houses or cars with details (price, location, type, size, condition).
2. **View Listings**: Users can see all listings in the system interface.
3. **Sort Listings**: Listings can be sorted by Price using implemented sorting algorithms.
4. **Data Persistence**: Listings are saved to a file-based storage database automatically to keep records persistent.

## 3. Data Structures Used
To fulfill the requirements of SEng2022, the following Data Structures were implemented entirely from scratch:
- **Linked List** (`LinkedList.h`): Used as the primary dynamic storage for all House and Car objects, allowing dynamic addition without reorganizing the array.
- **Hash Table** (`HashTable.h`): Implemented for fast O(1) searches of listings based on their unique ID.
- **Binary Search Tree (BST)** (`BST.h`): Implemented to efficiently store and retrieve properties in a sorted manner by price.
- **Queue** (`Queue.h`): Implemented to handle incoming inquiries or broker-client interactions in a First-In-First-Out (FIFO) manner.

## 4. Algorithms Used
- **Sorting**: **Bubble Sort** (`Algorithms.h`) was used to sort the LinkedList of items by price.
- **Searching**: **Linear Search** was implemented to iterate through the LinkedList to find items by location.
- **Tree Traversal**: **In-order Traversal** is used within the BST to extract items in perfectly sorted order.

## 5. Object-Oriented Programming (OOP)
- **Inheritance**: A base class `Listing` was created, which is inherited by `House` and `Car` to store specific attributes (e.g., bedrooms for houses, condition for cars).
- **Polymorphism**: Virtual methods were used (e.g., `getDetails()`) to override the display logic depending on whether the object is a House or Car.

## 6. Graphical User Interface (GUI)
The system was built with a C++ Native Windows Graphical User Interface (Win32 API) to provide a visually interactive experience where brokers can easily add and manage listings without using a command-line terminal.

## 7. Database Configuration
The project features a dual-system database:
1. **File Storage System**: The active implementation reads/writes to `database.txt` to ensure the project compiles out-of-the-box in VS Code using `g++`.
2. **MySQL Schema**: Included `schema.sql` for relational database modeling representation.
