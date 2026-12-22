#pragma once

#include <memory>
#include <memory_resource>
#include <deque>

#include "globals.hpp"

// =============================================================================
// Reverse-Mode Automatic Differentiation
//
// Automatic differentiation is a set of techniques used to find the gradient of
// a function in a computer program. Reverse-mode specifically finds the
// gradient in O(m) time where m is the number of outputs of the function. It
// does this by propagating adjoint values from the output node(s) of the
// computational graph (which is represented as a tape or Wengert list) of the
// function to it's parent nodes, following a reverse topological ordering of
// graph traversal. An adjoint for any node u in the graph is by definition;
// u_bar = dv/du.
//
// Now, suppose an output function L(y, z) exists and in the expression's
// dependency graph we perform two operations:
//    node y = f(x)
//    node z = g(x)
// Then we can say that the adjoints for nodes x, y, and z are
//    x_bar = dL/dx
//    y_bar = dL/dy
//    z_bar = dL/dz
// Using the chain rule we can determine dL/dx:
//    dL/dx = (dL/dy) * (dy/dx) + (dL/dz) (dz/dx)
// So in terms of adjoints the chain rule says,
//    x_bar = y_bar * (dy/dx) + z_bar * (dz/dx)
// Notice that in general for any intermediates h_i between x and L(y, z), the
// update to adjoint x_bar is:
//    x_bar += h_i * (dh_i/dx)
// This is the general form of the rule for backpropagating adjoints and once
// the adjoints backpropagate to the start of the computational graph, the
// vector of adjoint values of the variables at the start of the computational
// graph are the partial derivative values with respect to that variable for the
// gradient.
//
// Our use case for reverse automatic differentiation in Matrex is for our NADAM
// tuner which needs to calculate the gradient of the evaluation function.
// =============================================================================

class AD_Node;

//==============================================================================
// Automatic Differentiation Adjoint Class
//
// This class is an abstraction of an adjoint update - it takes references to
// the parent nodes and when called as a functor performs the backpropagation.
// Notice, this class is just the parent class of the derived classes which
// specify the functor definition depending on the operation in the
// computational graph (e.g. pow, tanh, addition, multiplication, etc).
//==============================================================================
class AD_Adjoint
{
  public:

    AD_Adjoint();

    ~AD_Adjoint() = default;

    AD_Adjoint(const double value);

    AD_Adjoint(Optional_Reference<AD_Node> parent_node);

    AD_Adjoint(Optional_Reference<AD_Node> left_node,
               Optional_Reference<AD_Node> right_node);

    virtual void operator()(MAYBE_UNUSED std::initializer_list<double> args) {};

    double& value() { return m_value; } // Value of this node's adjoint.

    const double& value() const { return m_value; }

    auto& left_node() // Value of the left parent's adjoint.
    {
        MATREX_ASSERT(m_left_node.has_ref(),
                      "Accessed AD Adjoint's left node that has an optional "
                      "reference of no value.");
        return m_left_node.get_ref();
    }

    auto& right_node() // Value of the right parent's adjoint.
    {
        MATREX_ASSERT(m_right_node.has_ref(),
                      "Accessed AD Adjoint's right node that has an optional "
                      "reference of no value.");
        return m_right_node.get_ref();
    }

    void set_value(const double value);

    AD_Adjoint operator+=(const AD_Adjoint& other);
    AD_Adjoint operator-=(const AD_Adjoint& other);

  private:

    double                      m_value = 0.0;
    Optional_Reference<AD_Node> m_left_node;
    Optional_Reference<AD_Node> m_right_node;
};

class AD_Adjoint_No_Op : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void operator()(
        MAYBE_UNUSED const std::initializer_list<double> args = {}) override;
};

class AD_Adjoint_Scalar : public AD_Adjoint
{
  public:

    AD_Adjoint_Scalar(Optional_Reference<AD_Node> parent, double derivative) :
        AD_Adjoint(parent), m_derivative(derivative)
    {
    }

    void operator()(std::initializer_list<double> args = {}) override;

  private:

    double m_derivative;
};

class AD_Adjoint_Addition : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void operator()(
        MAYBE_UNUSED const std::initializer_list<double> args = {}) override;
};

class AD_Adjoint_Subtraction : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void operator()(
        MAYBE_UNUSED const std::initializer_list<double> args = {}) override;
};

class AD_Adjoint_Multiplication : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void operator()(
        MAYBE_UNUSED const std::initializer_list<double> args = {}) override;
};

class AD_Adjoint_Division : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void operator()(
        MAYBE_UNUSED const std::initializer_list<double> args = {}) override;
};

class AD_Adjoint_Negation : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void operator()(
        MAYBE_UNUSED const std::initializer_list<double> args = {}) override;
};

class AD_Adjoint_Tanh : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void
    operator()(MAYBE_UNUSED const std::initializer_list<double> args) override;
};

class AD_Adjoint_Exp : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void
    operator()(MAYBE_UNUSED const std::initializer_list<double> args) override;
};

class AD_Adjoint_Sqrt : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void
    operator()(MAYBE_UNUSED const std::initializer_list<double> args) override;
};

class AD_Adjoint_Pow : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void
    operator()(MAYBE_UNUSED const std::initializer_list<double> args) override;
};

class AD_Adjoint_Exp2 : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void
    operator()(MAYBE_UNUSED const std::initializer_list<double> args) override;
};

class AD_Adjoint_Log2 : public AD_Adjoint
{
  public:

    using AD_Adjoint::AD_Adjoint;

    virtual void
    operator()(MAYBE_UNUSED const std::initializer_list<double> args) override;
};

//==============================================================================
// Automatic Differentiation Node Class
//
// This class is an abstraction of a computational graph's node which is an
// element of the AD Tape class.
//==============================================================================
class AD_Node
{
  public:

    AD_Node();

    AD_Node(const AD_Node&)                = delete;
    AD_Node& operator=(const AD_Node&)     = delete;
    AD_Node(AD_Node&&) noexcept            = default;
    AD_Node& operator=(AD_Node&&) noexcept = default;

    AD_Node(const double value);

    AD_Node(const double value, AD_Adjoint& adjoint);

    AD_Node(const double      value,
            AD_Adjoint&       adjoint,
            const std::size_t weight_index);

    double& value();

    const double& value() const;

    auto& adjoint() { return m_adjoint.get_ref(); }

    const auto& adjoint() const { return m_adjoint.get_ref(); }

    const auto& weight_index() const { return m_weight_index; }

  private:

    double m_value = 0.0;

    Optional_Reference<AD_Adjoint> m_adjoint;

    int64_t m_weight_index = -1;
};

//==============================================================================
// Automatic Differentiation Tape Class
//
// This class is an abstraction of a computational graph.
//==============================================================================
class AD_Tape
{
  public:

    explicit AD_Tape(
        Optional_Reference<std::pmr::memory_resource> upstream = {});

    // Adjoints are owned by the tape and the destructor is trivial which means
    // we can just release the storage and all the adjoints will be destroyed
    // together with no work from a destructor.
    template <typename Adjoint, typename... Args>
    AD_Adjoint& make_adjoint(Args&&... args)
    {
        static_assert(std::is_trivially_destructible_v<Adjoint>,
                      "Tape-owned adjoints must not require destruction.");
        return *std::pmr::polymorphic_allocator<Adjoint>(&m_adjoint_storage)
                    .template new_object<Adjoint>(std::forward<Args>(args)...);
    }

    std::reference_wrapper<AD_Node> push(AD_Node&& node);

    void clear();

    auto begin() { return m_tape.begin(); }

    auto end() { return m_tape.end(); }

    auto begin() const { return m_tape.begin(); }

    auto end() const { return m_tape.end(); }

  private:

    // Pool (i.e. keep memory allocated that has been disowned in a pool so
    // future objects don't have to allocate) the memory for the tape to improve
    // performance. Note, that this is the upstream resource for adjoint storage
    // meaning it gets it blocks of contigious memory from this pool.
    std::pmr::unsynchronized_pool_resource m_storage;

    // Allocate adjoints from large contiguous blocks sequentially. This is a
    // performance optimization because nodes which point to adjoints are
    // accessed in reverse sequential order. Note, that the sequential
    // allocations are not de-allocated until the storage is released (i.e.
    // de-allocations are done all at once).
    std::pmr::monotonic_buffer_resource m_adjoint_storage;

    std::pmr::deque<AD_Node> m_tape;
};

//==============================================================================
// Automatic Differentiation Value Class
//
// This class is the data type for each evaluation weight when passed into the
// evaluator. Through operator and function overloading, it automatically fills
// the tape with the nodes that represent the computational graph of the
// evaluation function.
//==============================================================================
struct AD_Value
{
    mutable Optional_Reference<AD_Tape> tape;
    Optional_Reference<AD_Node>         node;

    double& value()
    {
        MATREX_ASSERT(
            node.has_ref(),
            "Tried to access a node's value via AD Value but it has no value.");

        return node.get_ref().value();
    }

    const double& value() const
    {
        MATREX_ASSERT(
            node.has_ref(),
            "Tried to access a node's value via AD Value but it has no value.");

        return node.get_ref().value();
    }

    static AD_Value constant(Optional_Reference<AD_Tape> tape, double value)
    {
        return {.tape = tape,
                .node = tape.get_ref().push(
                    AD_Node(value,
                            tape.get_ref().make_adjoint<AD_Adjoint_No_Op>()))};
    }

    static AD_Value variable(Optional_Reference<AD_Tape> tape,
                             double                      value,
                             std::size_t                 weight_index)
    {
        return {.tape = tape,
                .node = tape.get_ref().push(
                    AD_Node(value,
                            tape.get_ref().make_adjoint<AD_Adjoint_No_Op>(),
                            weight_index))};
    }

    AD_Value operator+(const AD_Value& other) const
    {
        double result_value = value() + other.value();

        return {
            .tape = this->tape,
            .node = tape.get_ref().push(AD_Node(
                result_value,
                tape.get_ref().make_adjoint<AD_Adjoint_Addition>(node,
                                                                 other.node)))};
    }

    AD_Value operator-(const AD_Value& other) const
    {
        double result_value = value() - other.value();

        return {.tape = this->tape,
                .node = tape.get_ref().push(
                    AD_Node(result_value,
                            tape.get_ref().make_adjoint<AD_Adjoint_Subtraction>(
                                node,
                                other.node)))};
    }

    AD_Value operator/(const AD_Value& other) const
    {
        double result_value = value() / other.value();

        return {
            .tape = this->tape,
            .node = tape.get_ref().push(AD_Node(
                result_value,
                tape.get_ref().make_adjoint<AD_Adjoint_Division>(node,
                                                                 other.node)))};
    }

    AD_Value operator*(const AD_Value& other) const
    {
        double result_value = value() * other.value();

        return {.tape = this->tape,
                .node = tape.get_ref().push(AD_Node(
                    result_value,
                    tape.get_ref().make_adjoint<AD_Adjoint_Multiplication>(
                        node,
                        other.node)))};
    }

    AD_Value operator-() const
    {
        double result_value = -value();

        return {.tape = this->tape,
                .node = tape.get_ref().push(AD_Node(
                    result_value,
                    tape.get_ref().make_adjoint<AD_Adjoint_Negation>(node)))};
    }

    AD_Value operator+=(const AD_Value& other)
    {
        (*this) = (*this) + other;

        return (*this);
    }

    AD_Value operator-=(const AD_Value& other)
    {
        (*this) = (*this) - other;

        return (*this);
    }

    AD_Value operator/=(const AD_Value& other)
    {
        (*this) = (*this) / other;

        return (*this);
    }

    AD_Value operator*=(const AD_Value& other)
    {
        (*this) = (*this) * other;

        return (*this);
    }

    template <typename T>
    AD_Value operator+(const T other) const
    {
        return {
            .tape = this->tape,
            .node = tape.get_ref().push(AD_Node(
                value() + other,
                tape.get_ref().make_adjoint<AD_Adjoint_Scalar>(node, 1.0)))};
    }

    template <typename T>
    AD_Value operator-(const T other) const
    {
        return {
            .tape = this->tape,
            .node = tape.get_ref().push(AD_Node(
                value() - other,
                tape.get_ref().make_adjoint<AD_Adjoint_Scalar>(node, 1.0)))};
    }

    template <typename T>
    AD_Value operator/(const T other) const
    {
        return {
            .tape = this->tape,
            .node = tape.get_ref().push(AD_Node(
                value() / other,
                tape.get_ref().make_adjoint<AD_Adjoint_Scalar>(node,
                                                               1.0 / other)))};
    }

    template <typename T>
    AD_Value operator*(const T other) const
    {
        return {
            .tape = this->tape,
            .node = tape.get_ref().push(AD_Node(
                value() * other,
                tape.get_ref().make_adjoint<AD_Adjoint_Scalar>(node, other)))};
    }

    template <typename T>
    AD_Value operator+=(const T other)
    {
        (*this) = (*this) + other;

        return (*this);
    }

    template <typename T>
    AD_Value operator-=(const T other)
    {
        (*this) = (*this) - other;

        return (*this);
    }

    template <typename T>
    AD_Value operator/=(const T other)
    {
        (*this) = (*this) / other;

        return (*this);
    }

    template <typename T>
    AD_Value operator*=(const T other)
    {
        (*this) = (*this) * other;

        return (*this);
    }

    auto operator<=>(const AD_Value& other) const
    {
        return value() <=> other.value();
    }

    template <typename T>
    auto operator<=>(T other) const
    {
        return value() <=> other;
    }

    bool operator==(const AD_Value& other) const
    {
        return value() == other.value();
    }

    template <typename T>
    bool operator==(T other) const
    {
        return value() == other;
    }
};

template <typename T>
constexpr AD_Value operator+(const T other, const AD_Value& value)
{
    return value + other;
}

template <typename T>
constexpr AD_Value operator-(const T other, const AD_Value& value)
{
    return AD_Value::constant(value.tape, other) - value;
}

template <typename T>
constexpr AD_Value operator/(const T other, const AD_Value& value)
{
    return AD_Value::constant(value.tape, other) / value;
}

template <typename T>
constexpr AD_Value operator*(const T other, const AD_Value& value)
{
    return value * other;
}
