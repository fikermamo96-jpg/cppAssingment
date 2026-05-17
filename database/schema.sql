CREATE DATABASE IF NOT EXISTS BrokerDB;
USE BrokerDB;

CREATE TABLE IF NOT EXISTS Listings (
    id INT AUTO_INCREMENT PRIMARY KEY,
    type INT NOT NULL, /* 0: House, 1: Car */
    status INT NOT NULL, /* 0: Available, 1: Sold, 2: Rented */
    price DECIMAL(15, 2) NOT NULL,
    location VARCHAR(255) NOT NULL,
    dateAdded TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    
    /* House specific */
    bedrooms INT DEFAULT 0,
    size DECIMAL(10, 2) DEFAULT 0.0,
    
    /* Car specific */
    model VARCHAR(255) DEFAULT '',
    car_condition VARCHAR(50) DEFAULT ''
);

CREATE TABLE IF NOT EXISTS Inquiries (
    id INT AUTO_INCREMENT PRIMARY KEY,
    listing_id INT NOT NULL,
    client_name VARCHAR(255) NOT NULL,
    message TEXT NOT NULL,
    date_sent TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (listing_id) REFERENCES Listings(id) ON DELETE CASCADE
);
