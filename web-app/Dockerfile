FROM python:3.11-slim

# Install C/C++ compiler
RUN apt-get update && apt-get install -y g++ && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

# Compile your C/C++ file into an executable named solar_backend
RUN g++ C-OpenGL/main.cpp -o solar_backend

# Install Flask web server
RUN pip install flask gunicorn

EXPOSE 10000
CMD ["gunicorn", "--bind", "0.0.0.0:10000", "server:app"]
