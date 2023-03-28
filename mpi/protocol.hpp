#pragma once
#include <vector>
#include <cstddef>
#include <mpi.h>
#include "tsp.hpp"


namespace tsp::protocol {



    struct Message {
        enum Type : int{
            PartialSolution,
            Solution,
            Terminate
        };

        Type type;
        std::vector<std::byte> data{};

        Message(Type type, std::vector<std::byte>&& data) : type(type), data(std::move(data)){}

        Message(Type type) : type(type){}

        // deserialize the message in constructor
        Message(std::vector<std::byte>& buffer) {
            std::memcpy(&type, buffer.data(), sizeof(type));
            data = std::vector<std::byte>(buffer.data() + sizeof(type), buffer.data() + buffer.size());
        }

        // serialize the message
        std::vector<std::byte> Serialize() const {
            std::vector<std::byte> buffer(sizeof(type) + data.size());
            std::memcpy(buffer.data(), &type, sizeof(type));
            std::memcpy(buffer.data() + sizeof(type), data.data(), data.size());
            return buffer;
        }




    };

    void send(const Message& message, int dest){
        
        std::vector<std::byte> buffer = message.Serialize();
        MPI_Send(buffer.data(), buffer.size(), MPI_BYTE, dest, 0, MPI_COMM_WORLD);
    }

    void send(const PartialSolution& partial, int dest){
    
        Message message(Message::Type::PartialSolution, partial.Serialize());

        send(message, dest);
    }

    void send(const Solution& sol, int dest){
    
        Message message(Message::Type::Solution, sol.Serialize());

        send(message, dest);
    }

    Message recv(int source){
        MPI_Status status;
        int count;
        MPI_Probe(source, MPI_ANY_TAG, MPI_COMM_WORLD, &status);
        MPI_Get_count(&status, MPI_BYTE, &count);
        std::vector<std::byte> buffer(count);
        MPI_Recv(buffer.data(), count, MPI_BYTE, status.MPI_SOURCE, status.MPI_TAG, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        return Message(buffer);
    }



}