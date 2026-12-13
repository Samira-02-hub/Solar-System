FROM python:3.11-slim

# Install C++ compiler, FreeGLUT, and OpenGL libraries
RUN apt-get update && apt-get install -y \
    g++ \
    freeglut3-dev \
    libgl1-mesa-dev \
    libglu1-mesa-dev \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

# Compile main.cpp with FreeGLUT and OpenGL linked
RUN g++ C-OpenGL/main.cpp -lglut -lGLU -lGL -o solar_backend

# Install Flask web server
RUN pip install flask gunicorn

EXPOSE 10000
CMD ["gunicorn", "--bind", "0.0.0.0:10000", "server:app"]

