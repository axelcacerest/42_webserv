# Router Module

This module is responsible for matching incoming HTTP requests to the appropriate server configuration blocks and location contexts. Its main job is to analyze the URI and headers of the request, applying the defined routing rules to determine the correct path, root, index, and allowed methods for the requested resource.

## Main Responsibilities

1. **Server Matching**: Selecting the correct `server` block based on the `Host` header and listening port/IP.
2. **Location Resolution**: Finding the most specific `location` block matching the requested URI.
3. **Resource Mapping**: Translating the request URI to a physical file path using directives like `root` and `alias`.
4. **Access Control**: Validating if the requested HTTP method (e.g., GET, POST, DELETE) is permitted in the matched context.
5. **CGI Identification**: Determining if the request should be delegated to a CGI script.

## Integration

The Router acts as the bridge between the **Config module** (which holds the parsed `webserv` settings) and the **HTTP Request** (which contains the client's query). It outputs the definitive instructions so the server knows exactly *what* file to serve or *how* to handle the request.
