#pragma once

// Ported from MultiMC launcher/net/Sink.h (Apache-2.0)

#include "NetAction.h"

#include "Validator.h"

namespace Net {
class Sink
{
public: /* con/des */
    Sink() {};
    virtual ~Sink() {};

public: /* methods */
    virtual JobStatus init(QNetworkRequest & request) = 0;
    virtual JobStatus write(QByteArray & data) = 0;
    virtual JobStatus abort() = 0;
    virtual JobStatus finalize(QNetworkReply & reply) = 0;
    virtual bool hasLocalData() = 0;

    /**
     * 丢弃已经写入的半成品数据（默认什么都不做）。
     * 跟随重定向时由 Download 调用：上一跳的响应体不能算进目标文件。
     */
    virtual void discardPartialData() {}

    void addValidator(Validator * validator)
    {
        if(validator)
        {
            validators.push_back(std::shared_ptr<Validator>(validator));
        }
    }

protected: /* methods */
    bool finalizeAllValidators(QNetworkReply & reply)
    {
        for(auto & validator: validators)
        {
            if(!validator->validate(reply))
                return false;
        }
        return true;
    }
    bool failAllValidators()
    {
        bool success = true;
        for(auto & validator: validators)
        {
            success &= validator->abort();
        }
        return success;
    }
    bool initAllValidators(QNetworkRequest & request)
    {
        for(auto & validator: validators)
        {
            if(!validator->init(request))
                return false;
        }
        return true;
    }
    bool writeAllValidators(QByteArray & data)
    {
        for(auto & validator: validators)
        {
            if(!validator->write(data))
                return false;
        }
        return true;
    }

protected: /* data */
    std::vector<std::shared_ptr<Validator>> validators;
};
}
