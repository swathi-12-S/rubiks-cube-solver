FROM node:20-bookworm-slim

RUN apt-get update && apt-get install -y --no-install-recommends g++ && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY Model ./Model
COPY Solver ./Solver
COPY main.cpp ./
RUN g++ -std=c++14 -O2 -Wall -Wextra main.cpp Model/RubiksCube.cpp Model/RubiksCubeBitboard.cpp -o rubiks_solver

COPY server/package*.json ./server/
RUN cd server && npm install --omit=dev

COPY server ./server
COPY public ./public

ENV PORT=7860
ENV SOLVER_BIN=/app/rubiks_solver
EXPOSE 7860

CMD ["node", "server/server.js"]
