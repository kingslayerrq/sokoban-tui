#pragma once
#include <cstddef>
#include <utility>
#include <stdexcept>
#include <ostream>
#include <vector>

template <typename T>
class LinkedStack
{
private:
    struct Node
    {
        T value;
        Node *next;
    };
    Node *head;
    std::size_t size;

public:
    LinkedStack() : head(nullptr), size(0) {}

#pragma region const queries
    bool empty() const
    {
        return head == nullptr;
    }

    std::size_t getSize() const
    {
        return size;
    }
#pragma endregion

#pragma region operations
    void push(const T &val)
    {
        Node *newNode = new Node{
            val,
            head};
        head = newNode;
        ++size;
    }

    void pop()
    {
        if (empty())
        {
            throw std::out_of_range("Cannot pop from an empty stack");
        }
        Node *temp = head->next;
        delete head;
        head = temp;
        --size;
    }

    T& top()
    {
        if (empty())
        {
            throw std::out_of_range("Cannot access top of an empty stack");
        }
        return head->value;
    }

    const T& top() const
    {
        if (empty())
        {
            throw std::out_of_range("Cannot access top of an empty stack");
        }
        return head->value;
    }

    void clear()
    {
        while (head != nullptr)
        {
            Node *next = head->next;
            delete head;
            head = next;
        }
        size = 0;
    }

    /// @brief overload the print to print the stack from bottom to top(reverse)
    /// @param os 
    /// @param st 
    /// @return output stream
    friend std::ostream& operator<<(std::ostream& os, const LinkedStack<T>& st) {
        std::vector<const Node*> nodes;
        nodes.reserve(st.getSize());

        // walk
        const Node* cur = st.head;
        while (cur != nullptr) {
            nodes.push_back(cur);
            cur = cur->next;
        }

        // print reverse
        // !! std::size_t is unsigned, i >= 0 is always true, USE i>0, 
        for (std::size_t i = nodes.size(); i > 0; --i) {
            os << nodes[i-1]->value;
        }
        return os;
    }
#pragma endregion

    LinkedStack(const LinkedStack<T> &rhs) : head(nullptr), size(0)
    {
        if (rhs.empty())
            return;

        // !! anchor the head at top of the stack
        Node *cur = rhs.head;
        head = new Node{
            cur->value,
            nullptr};
        size = 1;
        // !! local helper tail
        Node *tail = head;
        cur = cur->next;
        while (cur != nullptr)
        {
            Node *next = new Node{
                cur->value,
                nullptr};

            tail->next = next;
            tail = tail->next;
            cur = cur->next;
            ++size;
        }
    }

    void swap(LinkedStack<T> &other)
    {
        using std::swap;
        swap(head, other.head);
        swap(size, other.size);
    }

    LinkedStack &operator=(LinkedStack<T> rhs)
    {
        this->swap(rhs);
        return *this;
    }

    ~LinkedStack()
    {
        clear();
    }
};
