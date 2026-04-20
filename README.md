# Author: Lana Teibo
# Student ID: N01739606

# Custom Micro HTTP/1.1 Server

## Project Overview
This project is a lightweight custom HTTP/1.1 web server built in C using the Berkeley Socket API.  
It manually handles client requests, parses HTTP request lines, serves static files, and returns proper HTTP responses.

## Features
- Built from scratch in C
- Uses Berkeley Socket API
- Supports TCP client connections
- Manually parses HTTP requests
- Supports GET requests
- Serves static HTML and CSS files
- Returns proper HTTP status codes:
  - 200 OK
  - 400 Bad Request
  - 404 Not Found
  - 405 Method Not Allowed
- Custom styled web pages
- Request logging with timestamps
- Blocks unsafe paths containing `..`

## Pages Available
- `/` → Home Page
- `/about` → About Page
- `/contact` → Contact Page
- Unknown routes → Custom 404 Page

## Technologies Used
- C Programming Language
- Berkeley Socket API
- TCP/IP Networking
- HTTP/1.1 Protocol
- HTML
- CSS

## Project Structure

micro-http-server/
├── src/
│ └── server.c
├── www/
│ ├── index.html
│ ├── about.html
│ ├── contact.html
│ ├── 404.html
│ └── style.css
└── README.md

## How to Compile

### Windows (MinGW)

```bash
gcc src/server.c -o server -lws2_32
