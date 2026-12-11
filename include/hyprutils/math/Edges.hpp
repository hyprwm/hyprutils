#pragma once
#include "hyprutils/memory/Casts.hpp"

#include <cstdint>

namespace Hyprutils::Math {

    /**
        * @brief Flag set of box edges
        */
    class CEdges {
      public:
        enum eEdges : uint8_t {
            NONE   = 0,
            TOP    = 1,
            LEFT   = 2,
            BOTTOM = 4,
            RIGHT  = 8,
        };

        CEdges() = default;
        CEdges(eEdges edges) : m_edges(edges) {}
        CEdges(uint8_t edges) : m_edges(Memory::sc<eEdges>(edges)) {}

        bool operator==(const CEdges& other) const {
            return m_edges == other.m_edges;
        }

        CEdges operator|(const CEdges& other) const {
            return m_edges | other.m_edges;
        }

        CEdges operator&(const CEdges& other) const {
            return m_edges & other.m_edges;
        }

        CEdges operator^(const CEdges& other) const {
            return m_edges ^ other.m_edges;
        }

        void operator|=(const CEdges& other) {
            m_edges = (*this | other).m_edges;
        }

        void operator&=(const CEdges& other) {
            m_edges = (*this & other).m_edges;
        }

        void operator^=(const CEdges& other) {
            m_edges = (*this ^ other).m_edges;
        }

        /**
            * @return if the edge set contains the top edge.
            */
        bool top() const {
            return m_edges & TOP;
        }

        /**
            * @return if the edge set contains the left edge.
            */
        bool left() const {
            return m_edges & LEFT;
        }

        /**
            * @return if the edge set contains the bottom edge.
            */
        bool bottom() const {
            return m_edges & BOTTOM;
        }

        /**
            * @return if the edge set contains the right edge.
            */
        bool right() const {
            return m_edges & RIGHT;
        }

        /**
            * @param top The state the top edge should be set to.
            */
        void setTop(bool top) {
            m_edges = Memory::sc<eEdges>((m_edges & ~TOP) | (TOP * top));
        }

        /**
            * @param left The state the left edge should be set to.
            */
        void setLeft(bool left) {
            m_edges = Memory::sc<eEdges>((m_edges & ~LEFT) | (LEFT * left));
        }

        /**
            * @param bottom The state the bottom edge should be set to.
            */
        void setBottom(bool bottom) {
            m_edges = Memory::sc<eEdges>((m_edges & ~BOTTOM) | (BOTTOM * bottom));
        }

        /**
            * @param right The state the right edge should be set to.
            */
        void setRight(bool right) {
            m_edges = Memory::sc<eEdges>((m_edges & ~RIGHT) | (RIGHT * right));
        }

        eEdges m_edges = NONE;
    };

}
