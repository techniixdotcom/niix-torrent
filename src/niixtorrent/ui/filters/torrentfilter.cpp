#include "torrentfilter.hpp"

#include <cctype>
#include <optional>
#include <stdexcept>
#include <vector>

#include "../../bittorrent/torrenthandle.hpp"
#include "../../bittorrent/torrentstatus.hpp"
#include "../../core/log.hpp"

using pt::BitTorrent::TorrentStatus;
using pt::UI::Filters::TorrentFilter;

namespace
{
    // Tokens

    enum class TokenType
    {
        And,
        Or,
        Operator,
        Number,
        String,
        Unit,
        Identifier,
        End
    };

    enum class Operator
    {
        Contains,
        Lt,
        Lte,
        Eq,
        Gt,
        Gte
    };

    struct Token
    {
        TokenType type;
        std::string text;
        size_t column;
    };

    class SyntaxError : public std::runtime_error
    {
    public:
        SyntaxError(std::string const& message, size_t column)
            : std::runtime_error(message + " at 1:" + std::to_string(column))
        {
        }
    };

    bool IsUnit(std::string const& word)
    {
        return word == "kb" || word == "mb" || word == "gb"
            || word == "kbps" || word == "mbps" || word == "gbps";
    }

    std::vector<Token> Tokenize(std::string const& input)
    {
        std::vector<Token> tokens;
        size_t i = 0;

        while (i < input.size())
        {
            char c = input[i];

            if (std::isspace(static_cast<unsigned char>(c)))
            {
                i++;
                continue;
            }

            size_t start = i;

            if (c == '"')
            {
                size_t end = input.find('"', i + 1);
                if (end == std::string::npos)
                {
                    throw SyntaxError("Syntax error - unterminated string", start);
                }

                tokens.push_back({ TokenType::String, input.substr(i + 1, end - i - 1), start });
                i = end + 1;
                continue;
            }

            if (c == '~' || c == '=')
            {
                tokens.push_back({ TokenType::Operator, std::string(1, c), start });
                i++;
                continue;
            }

            if (c == '<' || c == '>')
            {
                bool orEqual = i + 1 < input.size() && input[i + 1] == '=';
                tokens.push_back({ TokenType::Operator, input.substr(i, orEqual ? 2 : 1), start });
                i += orEqual ? 2 : 1;
                continue;
            }

            if (std::isdigit(static_cast<unsigned char>(c))
                || (c == '-' && i + 1 < input.size() && std::isdigit(static_cast<unsigned char>(input[i + 1]))))
            {
                i++;
                while (i < input.size() && std::isdigit(static_cast<unsigned char>(input[i]))) { i++; }

                if (i + 1 < input.size() && input[i] == '.' && std::isdigit(static_cast<unsigned char>(input[i + 1])))
                {
                    i++;
                    while (i < input.size() && std::isdigit(static_cast<unsigned char>(input[i]))) { i++; }
                }

                tokens.push_back({ TokenType::Number, input.substr(start, i - start), start });
                continue;
            }

            if (std::isalpha(static_cast<unsigned char>(c)))
            {
                while (i < input.size() && std::isalpha(static_cast<unsigned char>(input[i]))) { i++; }

                std::string word = input.substr(start, i - start);
                TokenType type = TokenType::Identifier;

                if (word == "and") { type = TokenType::And; }
                else if (word == "or") { type = TokenType::Or; }
                else if (IsUnit(word)) { type = TokenType::Unit; }

                tokens.push_back({ type, word, start });
                continue;
            }

            throw SyntaxError("Syntax error - unexpected character '" + std::string(1, c) + "'", start);
        }

        tokens.push_back({ TokenType::End, "", input.size() });
        return tokens;
    }

    // Comparisons

    template<typename TLeft, typename TRight>
    bool Compare(TLeft const& lhs, TRight const& rhs, Operator op)
    {
        switch (op)
        {
        case Operator::Lt:  return lhs < rhs;
        case Operator::Lte: return lhs <= rhs;
        case Operator::Eq:  return lhs == rhs;
        case Operator::Gt:  return lhs > rhs;
        case Operator::Gte: return lhs >= rhs;
        case Operator::Contains: break;
        }
        return false;
    }

    bool MatchesStatus(TorrentStatus::State state, std::string const& term)
    {
        using State = TorrentStatus::State;

        if (term == "error") { return state == State::Error; }
        if (term == "downloading")
        {
            return state == State::Downloading
                || state == State::DownloadingChecking
                || state == State::DownloadingMetadata
                || state == State::DownloadingPaused
                || state == State::DownloadingQueued;
        }
        if (term == "paused") { return state == State::DownloadingPaused || state == State::UploadingPaused; }
        if (term == "queued") { return state == State::DownloadingQueued || state == State::UploadingQueued; }
        if (term == "seeding") { return state == State::Uploading; }
        if (term == "uploading")
        {
            return state == State::Uploading
                || state == State::UploadingPaused
                || state == State::UploadingQueued;
        }
        return false;
    }

    double Multiplier(std::string const& unit)
    {
        if (unit == "kb" || unit == "kbps") { return 1024.0; }
        if (unit == "mb" || unit == "mbps") { return 1048576.0; }
        if (unit == "gb" || unit == "gbps") { return 1073741824.0; }
        return 1.0;
    }

    // Parser

    class Parser
    {
    public:
        explicit Parser(std::vector<Token> tokens)
            : m_tokens(std::move(tokens))
        {
        }

        TorrentFilter::Predicate Parse()
        {
            auto predicate = ParseOr();
            Expect(TokenType::End, "end of query");
            return predicate;
        }

    private:
        Token const& Peek() const { return m_tokens[m_pos]; }
        Token const& Next() { return m_tokens[m_pos++]; }

        Token const& Expect(TokenType type, std::string const& what)
        {
            if (Peek().type != type)
            {
                std::string found = Peek().type == TokenType::End ? "end of query" : "'" + Peek().text + "'";
                throw SyntaxError("Syntax error - expected " + what + " but found " + found, Peek().column);
            }
            return Next();
        }

        TorrentFilter::Predicate ParseOr()
        {
            std::vector<TorrentFilter::Predicate> terms = { ParseAnd() };

            while (Peek().type == TokenType::Or)
            {
                Next();
                terms.push_back(ParseAnd());
            }

            if (terms.size() == 1) { return terms.front(); }

            return [terms](TorrentStatus const& ts)
            {
                for (auto const& term : terms) { if (term(ts)) { return true; } }
                return false;
            };
        }

        TorrentFilter::Predicate ParseAnd()
        {
            std::vector<TorrentFilter::Predicate> terms = { ParsePredicate() };

            while (Peek().type == TokenType::And)
            {
                Next();
                terms.push_back(ParsePredicate());
            }

            if (terms.size() == 1) { return terms.front(); }

            return [terms](TorrentStatus const& ts)
            {
                for (auto const& term : terms) { if (!term(ts)) { return false; } }
                return true;
            };
        }

        TorrentFilter::Predicate ParsePredicate()
        {
            Token field = Expect(TokenType::Identifier, "a field name");
            Token opToken = Expect(TokenType::Operator, "an operator");
            Operator op = ToOperator(opToken.text);

            std::string const& name = field.text;
            bool numeric = name == "dl" || name == "ul" || name == "progress" || name == "size";
            bool text = name == "name" || name == "status" || name == "label";

            if (!numeric && !text)
            {
                throw SyntaxError("Unknown field: '" + name + "'", field.column);
            }

            Token const& value = Peek();

            if (text)
            {
                if (value.type != TokenType::String)
                {
                    throw SyntaxError("Invalid data type for field '" + name + "'", value.column);
                }

                return TextPredicate(name, op, Next().text);
            }

            if (value.type != TokenType::Number)
            {
                throw SyntaxError("Invalid data type for field '" + name + "'", value.column);
            }

            if (op == Operator::Contains)
            {
                throw SyntaxError("Operator '~' is not valid for field '" + name + "'", opToken.column);
            }

            double term = std::stod(Next().text);

            if (Peek().type == TokenType::Unit)
            {
                std::string unit = Next().text;
                bool speed = unit.size() == 4;

                if ((name == "size" && !speed) || ((name == "dl" || name == "ul") && speed))
                {
                    term *= Multiplier(unit);
                }
            }

            return NumericPredicate(name, op, term);
        }

        static Operator ToOperator(std::string const& text)
        {
            if (text == "~")  { return Operator::Contains; }
            if (text == "<")  { return Operator::Lt; }
            if (text == "<=") { return Operator::Lte; }
            if (text == ">")  { return Operator::Gt; }
            if (text == ">=") { return Operator::Gte; }
            return Operator::Eq;
        }

        static TorrentFilter::Predicate TextPredicate(std::string const& field, Operator op, std::string term)
        {
            if (field == "status")
            {
                return [term](TorrentStatus const& ts) { return MatchesStatus(ts.state, term); };
            }

            auto member = field == "name" ? &TorrentStatus::name : &TorrentStatus::labelName;

            if (op == Operator::Contains)
            {
                return [member, term](TorrentStatus const& ts) { return (ts.*member).find(term) != std::string::npos; };
            }

            return [member, op, term](TorrentStatus const& ts) { return Compare(ts.*member, term, op); };
        }

        static TorrentFilter::Predicate NumericPredicate(std::string const& field, Operator op, double term)
        {
            if (field == "dl") { return [op, term](TorrentStatus const& ts) { return Compare(static_cast<double>(ts.downloadPayloadRate), term, op); }; }
            if (field == "ul") { return [op, term](TorrentStatus const& ts) { return Compare(static_cast<double>(ts.uploadPayloadRate), term, op); }; }
            if (field == "progress") { return [op, term](TorrentStatus const& ts) { return Compare(ts.progress * 100.0, term, op); }; }
            return [op, term](TorrentStatus const& ts) { return Compare(static_cast<double>(ts.totalWanted), term, op); };
        }

        std::vector<Token> m_tokens;
        size_t m_pos = 0;
    };
}

// Filter

TorrentFilter::TorrentFilter(Predicate predicate)
    : m_predicate(std::move(predicate))
{
}

std::unique_ptr<TorrentFilter> TorrentFilter::Parse(std::string const& query, std::string& error)
{
    try
    {
        return std::unique_ptr<TorrentFilter>(new TorrentFilter(Parser(Tokenize(query)).Parse()));
    }
    catch (std::exception const& ex)
    {
        LOG(error) << "Failed to parse query: " << ex.what();
        error = ex.what();
    }

    return nullptr;
}

bool TorrentFilter::Includes(BitTorrent::TorrentHandle const& torrent) const
{
    return m_predicate(torrent.Status());
}
